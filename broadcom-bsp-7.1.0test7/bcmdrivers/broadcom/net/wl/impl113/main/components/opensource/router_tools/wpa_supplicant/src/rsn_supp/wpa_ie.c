/*
 * wpa_supplicant - WPA/RSN IE and KDE processing
 * Copyright (c) 2003-2018, Jouni Malinen <j@w1.fi>
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#include "includes.h"

#include "common.h"
#include "wpa.h"
#include "pmksa_cache.h"
#include "common/ieee802_11_defs.h"
#include "wpa_i.h"
#include "wpa_ie.h"

/**
 * wpa_parse_wpa_ie - Parse WPA/RSN IE
 * @wpa_ie: Pointer to WPA or RSN IE
 * @wpa_ie_len: Length of the WPA/RSN IE
 * @data: Pointer to data area for parsing results
 * Returns: 0 on success, -1 on failure
 *
 * Parse the contents of WPA or RSN IE and write the parsed data into data.
 */
int wpa_parse_wpa_ie(const u8 *wpa_ie, size_t wpa_ie_len,
		     struct wpa_ie_data *data)
{
	if (wpa_ie_len >= 1 && wpa_ie[0] == WLAN_EID_RSN)
		return wpa_parse_wpa_ie_rsn(wpa_ie, wpa_ie_len, data);
	if (wpa_ie_len >= 6 && wpa_ie[0] == WLAN_EID_VENDOR_SPECIFIC &&
	    wpa_ie[1] >= 4 &&
	    WPA_GET_BE32(&wpa_ie[2]) == RSNE_OVERRIDE_IE_VENDOR_TYPE)
		return wpa_parse_wpa_ie_rsn(wpa_ie, wpa_ie_len, data);
	if (wpa_ie_len >= 6 && wpa_ie[0] == WLAN_EID_VENDOR_SPECIFIC &&
	    wpa_ie[1] >= 4 &&
	    WPA_GET_BE32(&wpa_ie[2]) == RSNE_OVERRIDE_2_IE_VENDOR_TYPE)
		return wpa_parse_wpa_ie_rsn(wpa_ie, wpa_ie_len, data);
	return wpa_parse_wpa_ie_wpa(wpa_ie, wpa_ie_len, data);
}

static int wpa_gen_wpa_ie_wpa(u8 *wpa_ie, size_t wpa_ie_len,
			      int pairwise_cipher, int group_cipher,
			      int key_mgmt)
{
	u8 *pos;
	struct wpa_ie_hdr *hdr;
	u32 suite;

	if (wpa_ie_len < sizeof(*hdr) + WPA_SELECTOR_LEN +
	    2 + WPA_SELECTOR_LEN + 2 + WPA_SELECTOR_LEN)
		return -1;

	hdr = (struct wpa_ie_hdr *) wpa_ie;
	hdr->elem_id = WLAN_EID_VENDOR_SPECIFIC;
	RSN_SELECTOR_PUT(hdr->oui, WPA_OUI_TYPE);
	WPA_PUT_LE16(hdr->version, WPA_VERSION);
	pos = (u8 *) (hdr + 1);

	suite = wpa_cipher_to_suite(WPA_PROTO_WPA, group_cipher);
	if (suite == 0) {
		wpa_printf(MSG_WARNING, "Invalid group cipher (%d).",
			   group_cipher);
		return -1;
	}
	RSN_SELECTOR_PUT(pos, suite);
	pos += WPA_SELECTOR_LEN;

	*pos++ = 1;
	*pos++ = 0;
	suite = wpa_cipher_to_suite(WPA_PROTO_WPA, pairwise_cipher);
	if (suite == 0 ||
	    (!wpa_cipher_valid_pairwise(pairwise_cipher) &&
	     pairwise_cipher != WPA_CIPHER_NONE)) {
		wpa_printf(MSG_WARNING, "Invalid pairwise cipher (%d).",
			   pairwise_cipher);
		return -1;
	}
	RSN_SELECTOR_PUT(pos, suite);
	pos += WPA_SELECTOR_LEN;

	*pos++ = 1;
	*pos++ = 0;
	if (key_mgmt == WPA_KEY_MGMT_IEEE8021X) {
		RSN_SELECTOR_PUT(pos, WPA_AUTH_KEY_MGMT_UNSPEC_802_1X);
	} else if (key_mgmt == WPA_KEY_MGMT_PSK) {
		RSN_SELECTOR_PUT(pos, WPA_AUTH_KEY_MGMT_PSK_OVER_802_1X);
	} else if (key_mgmt == WPA_KEY_MGMT_WPA_NONE) {
		RSN_SELECTOR_PUT(pos, WPA_AUTH_KEY_MGMT_NONE);
	} else if (key_mgmt == WPA_KEY_MGMT_CCKM) {
		RSN_SELECTOR_PUT(pos, WPA_AUTH_KEY_MGMT_CCKM);
	} else {
		wpa_printf(MSG_WARNING, "Invalid key management type (%d).",
			   key_mgmt);
		return -1;
	}
	pos += WPA_SELECTOR_LEN;

	/* WPA Capabilities; use defaults, so no need to include it */

	hdr->len = (pos - wpa_ie) - 2;

	WPA_ASSERT((size_t) (pos - wpa_ie) <= wpa_ie_len);

	return pos - wpa_ie;
}

u16 rsn_supp_capab(struct wpa_sm *sm)
{
	u16 capab = 0;

	if (sm->wmm_enabled) {
		/* Advertise 16 PTKSA replay counters when using WMM */
		capab |= RSN_NUM_REPLAY_COUNTERS_16 << 2;
	}

#ifdef CONFIG_DRIVER_BRCM
	/*
	 * IEEE P802.11bn Table 9-bb15: MFPC/MFPR are properties of the
	 * Security Profile Number, not of the Reduced RSN Capabilities field.
	 * reduced_rsn_cap only carries:
	 *   bit 0 = Extended Key ID
	 *   bit 1 = OCVC
	 *   bits 2-7 = Reserved (must not be interpreted as MFPC/MFPR)
	 *
	 * sm->uhr_prof_mfpc / sm->uhr_prof_mfpr are populated from the
	 * normative Table 9-bb15 at profile selection time:
	 *   MFPR = 1 for all profiles 0-15.
	 *   MFPC = 1 only for profiles 3-7; 0 for all others.
	 */
	if (sm->uhr_sec_prof_active) {
		if (sm->uhr_prof_mfpc)
			capab |= WPA_CAPABILITY_MFPC;
		if (sm->uhr_prof_mfpr)
			capab |= WPA_CAPABILITY_MFPR;
		if (sm->uhr_ap_prof.reduced_rsn_cap & BIT(0))
			capab |= WPA_CAPABILITY_EXT_KEY_ID_FOR_UNICAST;
		if (sm->uhr_ap_prof.reduced_rsn_cap & BIT(1))
			capab |= WPA_CAPABILITY_OCVC;
		wpa_printf(MSG_DEBUG,
			   "UHR: RSN Caps from profile %u (mfpc=%d mfpr=%d) capab=0x%04x",
			   sm->uhr_sec_prof_num,
			   (int)sm->uhr_prof_mfpc, (int)sm->uhr_prof_mfpr,
			   capab);
	} else {
#endif /* CONFIG_DRIVER_BRCM */
		if (sm->mfp)
			capab |= WPA_CAPABILITY_MFPC;
		if (sm->mfp == 2)
			capab |= WPA_CAPABILITY_MFPR;
		if (sm->ocv)
			capab |= WPA_CAPABILITY_OCVC;
#ifdef CONFIG_DRIVER_BRCM
	}
#endif /* CONFIG_DRIVER_BRCM */

	if (sm->ext_key_id)
		capab |= WPA_CAPABILITY_EXT_KEY_ID_FOR_UNICAST;
#ifdef CONFIG_DRIVER_BRCM
	if (sm->spp_amsdu == 1) {
		capab |= WPA_CAPABILITY_SPP_A_MSDU_CAPABLE;
	}
	if (sm->spp_amsdu == 2) {
		capab |= WPA_CAPABILITY_SPP_A_MSDU_REQUIRED;
	}
	if (sm->spp_amsdu == 3) {
		capab |= (WPA_CAPABILITY_SPP_A_MSDU_CAPABLE | WPA_CAPABILITY_SPP_A_MSDU_REQUIRED);
	}
#endif /* CONFIG_DRIVER_BRCM */

	return capab;
}

static int wpa_gen_wpa_ie_rsn(u8 *rsn_ie, size_t rsn_ie_len,
			      int pairwise_cipher, int group_cipher,
			      int key_mgmt, int mgmt_group_cipher,
			      struct wpa_sm *sm)
{
	u8 *pos;
	struct rsn_ie_hdr *hdr;
	u32 suite;

	if (rsn_ie_len < sizeof(*hdr) + RSN_SELECTOR_LEN +
	    2 + RSN_SELECTOR_LEN + 2 + RSN_SELECTOR_LEN + 2 +
	    (sm->cur_pmksa ? 2 + PMKID_LEN : 0)) {
		wpa_printf(MSG_DEBUG, "RSN: Too short IE buffer (%lu bytes)",
			   (unsigned long) rsn_ie_len);
		return -1;
	}

	hdr = (struct rsn_ie_hdr *) rsn_ie;
	hdr->elem_id = WLAN_EID_RSN;
	WPA_PUT_LE16(hdr->version, RSN_VERSION);
	pos = (u8 *) (hdr + 1);

	suite = wpa_cipher_to_suite(WPA_PROTO_RSN, group_cipher);
	if (suite == 0) {
		wpa_printf(MSG_WARNING, "Invalid group cipher (%d).",
			   group_cipher);
		return -1;
	}
	RSN_SELECTOR_PUT(pos, suite);
	pos += RSN_SELECTOR_LEN;

	*pos++ = 1;
	*pos++ = 0;
	suite = wpa_cipher_to_suite(WPA_PROTO_RSN, pairwise_cipher);
	if (suite == 0 ||
	    (!wpa_cipher_valid_pairwise(pairwise_cipher) &&
	     pairwise_cipher != WPA_CIPHER_NONE)) {
		wpa_printf(MSG_WARNING, "Invalid pairwise cipher (%d).",
			   pairwise_cipher);
		return -1;
	}
	RSN_SELECTOR_PUT(pos, suite);
	pos += RSN_SELECTOR_LEN;

	*pos++ = 1;
	*pos++ = 0;
	if (key_mgmt == WPA_KEY_MGMT_IEEE8021X) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_UNSPEC_802_1X);
	} else if (key_mgmt == WPA_KEY_MGMT_PSK) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_PSK_OVER_802_1X);
	} else if (key_mgmt == WPA_KEY_MGMT_CCKM) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_CCKM);
#ifdef CONFIG_IEEE80211R
	} else if (key_mgmt == WPA_KEY_MGMT_FT_IEEE8021X) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_802_1X);
#ifdef CONFIG_SHA384
	} else if (key_mgmt == WPA_KEY_MGMT_FT_IEEE8021X_SHA384) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_802_1X_SHA384);
#endif /* CONFIG_SHA384 */
	} else if (key_mgmt == WPA_KEY_MGMT_FT_PSK) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_PSK);
#endif /* CONFIG_IEEE80211R */
	} else if (key_mgmt == WPA_KEY_MGMT_IEEE8021X_SHA256) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_802_1X_SHA256);
	} else if (key_mgmt == WPA_KEY_MGMT_PSK_SHA256) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_PSK_SHA256);
#ifdef CONFIG_SAE
	} else if (key_mgmt == WPA_KEY_MGMT_SAE) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_SAE);
	} else if (key_mgmt == WPA_KEY_MGMT_SAE_EXT_KEY) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_SAE_EXT_KEY);
	} else if (key_mgmt == WPA_KEY_MGMT_FT_SAE) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_SAE);
	} else if (key_mgmt == WPA_KEY_MGMT_FT_SAE_EXT_KEY) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_SAE_EXT_KEY);
#endif /* CONFIG_SAE */
	} else if (key_mgmt == WPA_KEY_MGMT_IEEE8021X_SUITE_B_192) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_802_1X_SUITE_B_192);
	} else if (key_mgmt == WPA_KEY_MGMT_IEEE8021X_SUITE_B) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_802_1X_SUITE_B);
#ifdef CONFIG_FILS
	} else if (key_mgmt & WPA_KEY_MGMT_FILS_SHA256) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FILS_SHA256);
	} else if (key_mgmt & WPA_KEY_MGMT_FILS_SHA384) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FILS_SHA384);
#ifdef CONFIG_IEEE80211R
	} else if (key_mgmt & WPA_KEY_MGMT_FT_FILS_SHA256) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_FILS_SHA256);
	} else if (key_mgmt & WPA_KEY_MGMT_FT_FILS_SHA384) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_FT_FILS_SHA384);
#endif /* CONFIG_IEEE80211R */
#endif /* CONFIG_FILS */
#ifdef CONFIG_OWE
	} else if (key_mgmt & WPA_KEY_MGMT_OWE) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_OWE);
#endif /* CONFIG_OWE */
#ifdef CONFIG_DPP
	} else if (key_mgmt & WPA_KEY_MGMT_DPP) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_DPP);
#endif /* CONFIG_DPP */
#ifdef CONFIG_SHA384
	} else if (key_mgmt == WPA_KEY_MGMT_IEEE8021X_SHA384) {
		RSN_SELECTOR_PUT(pos, RSN_AUTH_KEY_MGMT_802_1X_SHA384);
#endif /* CONFIG_SHA384 */
	} else {
		wpa_printf(MSG_WARNING, "Invalid key management type (%d).",
			   key_mgmt);
		return -1;
	}
	pos += RSN_SELECTOR_LEN;

	/* RSN Capabilities */
	WPA_PUT_LE16(pos, rsn_supp_capab(sm));
	pos += 2;

	if (sm->cur_pmksa) {
		/* PMKID Count (2 octets, little endian) */
		*pos++ = 1;
		*pos++ = 0;
		/* PMKID */
		os_memcpy(pos, sm->cur_pmksa->pmkid, PMKID_LEN);
		pos += PMKID_LEN;
	}

	if (wpa_cipher_valid_mgmt_group(mgmt_group_cipher)) {
		if (!sm->cur_pmksa) {
			/* PMKID Count */
			WPA_PUT_LE16(pos, 0);
			pos += 2;
		}

		/* Management Group Cipher Suite */
		RSN_SELECTOR_PUT(pos, wpa_cipher_to_suite(WPA_PROTO_RSN,
							  mgmt_group_cipher));
		pos += RSN_SELECTOR_LEN;
	}

	hdr->len = (pos - rsn_ie) - 2;

	WPA_ASSERT((size_t) (pos - rsn_ie) <= rsn_ie_len);

	return pos - rsn_ie;
}

/**
 * wpa_gen_wpa_ie - Generate WPA/RSN IE based on current security policy
 * @sm: Pointer to WPA state machine data from wpa_sm_init()
 * @wpa_ie: Pointer to memory area for the generated WPA/RSN IE
 * @wpa_ie_len: Maximum length of the generated WPA/RSN IE
 * Returns: Length of the generated WPA/RSN IE or -1 on failure
 */
int wpa_gen_wpa_ie(struct wpa_sm *sm, u8 *wpa_ie, size_t wpa_ie_len)
{
	if (sm->proto == WPA_PROTO_RSN)
		return wpa_gen_wpa_ie_rsn(wpa_ie, wpa_ie_len,
					  sm->pairwise_cipher,
					  sm->group_cipher,
					  sm->key_mgmt, sm->mgmt_group_cipher,
					  sm);
	else
		return wpa_gen_wpa_ie_wpa(wpa_ie, wpa_ie_len,
					  sm->pairwise_cipher,
					  sm->group_cipher,
					  sm->key_mgmt);
}

int wpa_gen_rsnxe(struct wpa_sm *sm, u8 *rsnxe, size_t rsnxe_len)
{
	u8 *pos = rsnxe;
	u64 capab = 0, tmp;
	size_t flen;

	if (wpa_key_mgmt_sae(sm->key_mgmt) &&
	    (sm->sae_pwe == SAE_PWE_HASH_TO_ELEMENT ||
	     sm->sae_pwe == SAE_PWE_BOTH || sm->sae_pk)) {
		capab |= BIT(WLAN_RSNX_CAPAB_SAE_H2E);
#ifdef CONFIG_SAE_PK
		if (sm->sae_pk)
			capab |= BIT(WLAN_RSNX_CAPAB_SAE_PK);
#endif /* CONFIG_SAE_PK */
	}

	if (sm->secure_ltf)
		capab |= BIT(WLAN_RSNX_CAPAB_SECURE_LTF);
	if (sm->secure_rtt)
		capab |= BIT(WLAN_RSNX_CAPAB_SECURE_RTT);
	if (sm->prot_range_neg)
		capab |= BIT(WLAN_RSNX_CAPAB_URNM_MFPR);
	if (sm->prot_range_neg_x20)
		capab |= BIT(WLAN_RSNX_CAPAB_URNM_MFPR_X20);
	if (sm->ssid_protection)
		capab |= BIT(WLAN_RSNX_CAPAB_SSID_PROTECTION);
	if (sm->spp_amsdu)
		capab |= BIT(WLAN_RSNX_CAPAB_SPP_A_MSDU);
	if (sm->sae_pw_id_change)
		capab |= BIT_ULL(WLAN_RSNX_CAPAB_SAE_PW_ID_CHANGE);

#ifdef CONFIG_DRIVER_BRCM
	/*
	 * IEEE P802.11bn Sec. 37.32: when a Security Profile is active, the RSNXE
	 * must match the profile exactly.  Take profile-mandated bits from the
	 * AP's ext_rsn_cap only when the STA locally supports them; bits that
	 * are derived from sm->* state (URNM-MFPR, SSID-Protection, SPP-AMSDU,
	 * SAE-PW-ID-Change, etc.) are re-derived here to avoid advertising
	 * capabilities the STA was not built with.
	 */
	if (sm->uhr_sec_prof_active && sm->uhr_ap_prof.ext_rsn_cap_len > 0) {
		u8 filtered[8];
		u8 elen = sm->uhr_ap_prof.ext_rsn_cap_len;
		u8 i;

		/* Start from the locally-computed capab bitmap already built
		 * above (which reflects only what this STA actually supports),
		 * then OR in any profile-specific bits from the AP that are
		 * outside the locally-derived set (e.g. profile-mandated OCVC).
		 */
		os_memset(filtered, 0, sizeof(filtered));
		for (i = 0; i < elen && i < (u8)sizeof(filtered); i++)
			filtered[i] = sm->uhr_ap_prof.ext_rsn_cap[i];
		/* Mask off any bits already computed from sm->* fields so we
		 * do not double-set them from the AP's raw bytes.
		 */
		if (capab) {
			for (i = 0; i < (u8)sizeof(filtered); i++)
				filtered[i] &= ~(u8)((capab >> (i * 8)) & 0xff);
		}

		/*
		 * IEEE P802.11bn: an SMD-level association is only initiated when
		 * BOTH the non-AP MLD and the AP MLD set the SMD bit (37) in their
		 * respective RSNXEs. This STA does not implement the SMD-ME (no
		 * dot11SMDImplemented support), so it must never advertise SMD
		 * capability here even if the AP's Security Profile IE had it set -
		 * otherwise blindly copying the AP's ext_rsn_cap byte through would
		 * make the STA falsely claim SMD support it doesn't have.
		 */
		filtered[WLAN_RSNX_CAPAB_SMD / 8] &=
			~BIT(WLAN_RSNX_CAPAB_SMD % 8);

		/*
		 * IEEE P802.11bi Draft: "Unauthenticated EPPKE supported" (bit
		 * 36, renamed from "CPE Frame Authorization Activated") describes
		 * an unauthenticated PASN-style EPPKE exchange. This general
		 * wpa_gen_rsnxe() path only ever builds the RSNXE for a standard
		 * *authenticated* SAE/FT/802.1X (Re)Association - it never enters
		 * an unauthenticated-PASN-style flow (that is tracked separately,
		 * e.g. proximity_ranging.c's PR_PASN_*_UNAUTH). So this bit must
		 * never be copied through from the AP here, for the same reason
		 * as SMD above - the STA does not implement this mode in this
		 * code path and must not falsely claim it.
		 */
		filtered[WLAN_RSNX_CAPAB_UNAUTH_EPPKE / 8] &=
			~BIT(WLAN_RSNX_CAPAB_UNAUTH_EPPKE % 8);

		/*
		 * IEEE P802.11bn Draft 2.0 (Table 9-bb18): KEK in PASN (bit 18)
		 * is no longer a static "must match the profile" field - it was
		 * removed from the profile table entirely. It is instead set
		 * dynamically per 12.16.9.1: "The KEK In PASN field is set to 1
		 * when EPPKE is used." EPPKE is used only for Security Profiles
		 * 0-2 (Table 9-bb15: Profile 0 = EPPKE, 1 = EPPKE+SAE_EXT_KEY,
		 * 2 = EPPKE+FT_SAE_EXT_KEY). Note profiles 1/2 collapse to the
		 * same sm->key_mgmt as non-EPPKE profiles 9/10 (SAE_EXT_KEY /
		 * FT_SAE_EXT_KEY), so key_mgmt alone cannot distinguish EPPKE
		 * use - the negotiated profile number must be used instead.
		 */
		if (sm->uhr_sec_prof_num <= 2) {
			/* KEK-in-PASN lives in filtered[2]; if the AP's advertised
			 * ext_rsn_cap was shorter than 3 octets, extend elen (and
			 * the length-nibble in the header byte) so this bit is
			 * actually transmitted instead of being silently dropped
			 * by the os_memcpy(..., elen) below. */
			if (elen < (WLAN_RSNX_CAPAB_KEK_IN_PASN / 8) + 1) {
				elen = (WLAN_RSNX_CAPAB_KEK_IN_PASN / 8) + 1;
				filtered[0] = (filtered[0] & 0xf0) |
					((elen - 1) & 0x0f);
			}
			filtered[WLAN_RSNX_CAPAB_KEK_IN_PASN / 8] |=
				BIT(WLAN_RSNX_CAPAB_KEK_IN_PASN % 8);
		} else {
			filtered[WLAN_RSNX_CAPAB_KEK_IN_PASN / 8] &=
				~BIT(WLAN_RSNX_CAPAB_KEK_IN_PASN % 8);
		}

		if (rsnxe_len < (size_t)(2 + elen))
			return -1;
		*pos++ = WLAN_EID_RSNX;
		*pos++ = elen;
		os_memcpy(pos, filtered, elen);
		pos += elen;
		wpa_printf(MSG_DEBUG,
			   "UHR: RSNXE from Security Profile ext_rsn_cap len=%u (filtered)",
			   elen);
		return pos - rsnxe;
	}
#endif /* CONFIG_DRIVER_BRCM */

	if (!capab)
		return 0; /* no supported extended RSN capabilities */
	tmp = capab;
	flen = 0;
	while (tmp) {
		flen++;
		tmp >>= 8;
	}
	if (rsnxe_len < 2 + flen)
		return -1;
	capab |= flen - 1; /* bit 0-3 = Field length (n - 1) */

	*pos++ = WLAN_EID_RSNX;
	*pos++ = flen;
	while (capab) {
		*pos++ = capab & 0xff;
		capab >>= 8;
	}

	return pos - rsnxe;
}

#ifdef CONFIG_DRIVER_BRCM
/**
 * wpa_gen_uhr_sec_profile_ie - Build UHR Security Profile IE (EID=255 ext=162)
 *
 * The IE encodes the STA's desired profile bitmap into the standard
 * variable-length bitmap field defined by IEEE P802.11bn.
 *
 * Returns: allocated wpabuf with the IE on success, NULL on failure.
 */
struct wpabuf *wpa_gen_uhr_sec_profile_ie(struct wpa_sm *sm)
{
	struct wpabuf *buf;
	u32  bitmap;
	u8   bitmap_octets;
	u8   spi;
	u8   ie_body_len;
	u32  tmp;
	u8   i;
	u64  capab = 0;
	u8   ext_rsn_cap[8];
	u8   ext_rsn_cap_len = 0;

	if (!sm) {
		wpa_printf(MSG_DEBUG, "UHR: gen_ie: NULL sm");
		return NULL;
	}

	bitmap = sm->uhr_sta_prof_bitmap;
	if (!bitmap) {
		/* Legacy AP: uhr_sta_prof_bitmap was reset; fall back to the
		 * desired bitmap so the IE is still included as required by
		 * IEEE P802.11bn when dot11SecurityProfileActivated is true. */
		bitmap = sm->uhr_desired_bitmap;
	}
	if (!bitmap) {
		wpa_printf(MSG_DEBUG, "UHR: gen_ie: bitmap is 0, skip IE");
		return NULL;
	}

	/* Determine number of significant octets in the bitmap.
	 * bitmap != 0 is guaranteed by the early-exit above, so the
	 * while loop always executes at least once. */
	bitmap_octets = 0;
	tmp = bitmap;
	while (tmp) {
		bitmap_octets++;
		tmp >>= 8;
	}

	/*
	 * Build Extended RSN Capabilities field per IEEE P802.11bn.
	 * The field encoding mirrors the standard RSNXE capability bitmap:
	 * bits[3:0] of the first byte = number of additional bytes that follow,
	 * bits[7:4] onward carry the capability flags starting at bit 4.
	 * Advertise the same capabilities the STA would put in the RSNXE.
	 */
	if (wpa_key_mgmt_sae(sm->key_mgmt) &&
	    (sm->sae_pwe == SAE_PWE_HASH_TO_ELEMENT ||
	     sm->sae_pwe == SAE_PWE_BOTH || sm->sae_pk))
		capab |= BIT(WLAN_RSNX_CAPAB_SAE_H2E);
#ifdef CONFIG_SAE_PK
	if (sm->sae_pk)
		capab |= BIT(WLAN_RSNX_CAPAB_SAE_PK);
#endif /* CONFIG_SAE_PK */
	if (sm->secure_ltf)
		capab |= BIT(WLAN_RSNX_CAPAB_SECURE_LTF);
	if (sm->secure_rtt)
		capab |= BIT(WLAN_RSNX_CAPAB_SECURE_RTT);
	if (sm->prot_range_neg)
		capab |= BIT(WLAN_RSNX_CAPAB_URNM_MFPR);
	if (sm->prot_range_neg_x20)
		capab |= BIT(WLAN_RSNX_CAPAB_URNM_MFPR_X20);
	if (sm->ssid_protection)
		capab |= BIT(WLAN_RSNX_CAPAB_SSID_PROTECTION);
	if (sm->spp_amsdu)
		capab |= BIT(WLAN_RSNX_CAPAB_SPP_A_MSDU);
	if (sm->sae_pw_id_change)
		capab |= BIT_ULL(WLAN_RSNX_CAPAB_SAE_PW_ID_CHANGE);
	if (sm->urnm_mfpr == 2)
		capab |= BIT(WLAN_RSNX_CAPAB_URNM_MFPR);

	if (capab) {
		u64 tmp64 = capab;

		/* Determine how many bytes are needed to hold capability bits */
		ext_rsn_cap_len = 0;
		while (tmp64) {
			ext_rsn_cap_len++;
			tmp64 >>= 8;
		}
		os_memset(ext_rsn_cap, 0, sizeof(ext_rsn_cap));
		for (i = 0; i < ext_rsn_cap_len; i++)
			ext_rsn_cap[i] = (u8)((capab >> (i * 8)) & 0xff);

		/*
		 * Encode the length of additional bytes into bits[3:0] of the
		 * first byte. The first byte itself is not counted, so the
		 * length field value = ext_rsn_cap_len - 1.
		 */
		ext_rsn_cap[0] = (ext_rsn_cap[0] & 0xf0) |
				 ((ext_rsn_cap_len - 1) & 0x0f);
	}

	/*
	 * IE body: ExtEID(1) + Reduced-RSN-Cap(1) + SPI(1) + bitmap(bitmap_octets)
	 *        + Extended-RSN-Cap(ext_rsn_cap_len)
	 */
	ie_body_len = (u8)(3 + bitmap_octets + ext_rsn_cap_len);

	buf = wpabuf_alloc(2 + ie_body_len);
	if (!buf) {
		wpa_printf(MSG_ERROR, "UHR: gen_ie: OOM");
		return NULL;
	}

	{
		/* Reduced RSN Capabilities: bit 0 = Ext Key ID, bit 1 = OCVC
		 * (IEEE P802.11bn Figure 9-aa73). Must match the RSNE. */
		u8 reduced_rsn_cap = 0;
		if (sm->ext_key_id)
			reduced_rsn_cap |= BIT(0);
		if (sm->ocv)
			reduced_rsn_cap |= BIT(1);

		wpabuf_put_u8(buf, 255);          /* EID = 255 (extended) */
		wpabuf_put_u8(buf, ie_body_len);  /* Length */
		wpabuf_put_u8(buf, EXT_MNG_UHR_SEC_INFO_ID); /* Ext ID = 162 */
		wpabuf_put_u8(buf, reduced_rsn_cap);
	}

	/* SPI: upper nibble = 0 vendor profiles, lower nibble = bitmap_octets */
	spi = (u8)(bitmap_octets & 0x0f);
	wpabuf_put_u8(buf, spi);

	/* Bitmap octets: little-endian */
	for (i = 0; i < bitmap_octets; i++)
		wpabuf_put_u8(buf, (u8)((bitmap >> (i * 8)) & 0xff));

	/* Extended RSN Capabilities field (omitted when no capabilities set) */
	for (i = 0; i < ext_rsn_cap_len; i++)
		wpabuf_put_u8(buf, ext_rsn_cap[i]);

	wpa_printf(MSG_DEBUG,
		   "UHR: Generated Security Profile IE: bitmap=0x%08x octets=%u ext_rsn_cap_len=%u",
		   bitmap, bitmap_octets, ext_rsn_cap_len);
	return buf;
}
#endif /* CONFIG_DRIVER_BRCM */
