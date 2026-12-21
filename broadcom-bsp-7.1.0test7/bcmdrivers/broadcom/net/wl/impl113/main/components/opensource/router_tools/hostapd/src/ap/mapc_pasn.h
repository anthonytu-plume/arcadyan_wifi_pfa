/*
 * MAPC security negotiation - PASN glue for the AP (requesting/responding)
 * Copyright (c) 2026, Broadcom
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#ifndef MAPC_PASN_H
#define MAPC_PASN_H

struct hostapd_data;

#ifdef CONFIG_DRIVER_BRCM_UHR

/*
 * MAPC security negotiation (IEEE P802.11bn/D2.0 37.15.1.3).
 *
 * The requesting AP follows the requirements specified for a non-AP STA
 * (originator) and so drives the PASN *initiator* role; the responding AP
 * follows those specified for an AP (responder). Per 37.15.1.3.2 the base AKM
 * is SAE with AKM suite selector 00-0F-AC:24 (SAE-EXT-KEY), and the SSID used
 * as the seed in the hash-to-element method is the MAPCID.
 */

/* Begin MAPC security negotiation with peer_addr as the requesting AP.
 *
 * akmp selects the authentication algorithm:
 *
 *   WPA_KEY_MGMT_SAE_EXT_KEY - SAE as the base AKM with AKM suite selector
 *       00-0F-AC:24, as specified by 37.15.1.3.2. Yields an RSN with mutual
 *       authentication (4.5.4.2). Requires an SAE credential and a
 *       non-wildcard MAPCID, which is used as the hash-to-element SSID seed.
 *
 *   WPA_KEY_MGMT_PASN - PASN with no base AKM. The PMK is the fixed default
 *       value and no SAE exchange takes place, so no SAE credential and no
 *       MAPCID value are needed (a wildcard MAPCID is fine). Per 4.5.4.2 the
 *       resulting PTKSA is *not* mutually authenticated and MAPC is then a
 *       non-RSN protocol; intended for bring-up rather than deployment.
 *
 * mapcid/mapcid_len is the MAPCID; it may be NULL/0 (wildcard) only when akmp
 * is WPA_KEY_MGMT_PASN.
 *
 * beacon_rsne/beacon_rsnxe are the responding AP's elements as received in the
 * MAPC Discovery Request or Response frame; 37.15.1.3.2 requires these to be
 * used as the Beacon RSNE/RSNXE in the MIC computation.
 */
int hostapd_mapc_pasn_start(struct hostapd_data *hapd, const u8 *peer_addr,
			    int akmp,
			    const u8 *mapcid, size_t mapcid_len,
			    const u8 *beacon_rsne, size_t beacon_rsne_len,
			    const u8 *beacon_rsnxe, size_t beacon_rsnxe_len);

/* Feed an Authentication frame body received inside a MAPC Negotiation frame
 * (MAPC Negotiation Type 0) to the MAPC PASN state machine for peer_addr.
 */
int hostapd_mapc_pasn_rx_auth_body(struct hostapd_data *hapd,
				   const u8 *peer_addr,
				   const u8 *body, size_t body_len);

/* Drop any MAPC PASN state held for peer_addr (or all peers if NULL). */
void hostapd_mapc_pasn_deinit(struct hostapd_data *hapd, const u8 *peer_addr);

/* TRUE once a PTKSA has been established with peer_addr. */
bool hostapd_mapc_pasn_ptksa_established(struct hostapd_data *hapd,
					 const u8 *peer_addr);

/* Build this AP's MAPC RSNE for the given AKM and push it to the driver, which
 * includes it in the MAPC Discovery Request/Response frames it builds
 * (37.15.1.2). Call once per BSS before MAPC discovery starts.
 */
int hostapd_mapc_pasn_push_local_rsne(struct hostapd_data *hapd, int akmp);

#else /* CONFIG_DRIVER_BRCM_UHR */

static inline int
hostapd_mapc_pasn_start(struct hostapd_data *hapd, const u8 *peer_addr,
			int akmp,
			const u8 *mapcid, size_t mapcid_len,
			const u8 *beacon_rsne, size_t beacon_rsne_len,
			const u8 *beacon_rsnxe, size_t beacon_rsnxe_len)
{
	return -1;
}

static inline int
hostapd_mapc_pasn_rx_auth_body(struct hostapd_data *hapd, const u8 *peer_addr,
			       const u8 *body, size_t body_len)
{
	return -1;
}

static inline void
hostapd_mapc_pasn_deinit(struct hostapd_data *hapd, const u8 *peer_addr)
{
}

static inline bool
hostapd_mapc_pasn_ptksa_established(struct hostapd_data *hapd,
				    const u8 *peer_addr)
{
	return false;
}

static inline int
hostapd_mapc_pasn_push_local_rsne(struct hostapd_data *hapd, int akmp)
{
	return -1;
}

#endif /* CONFIG_DRIVER_BRCM_UHR */

#endif /* MAPC_PASN_H */
