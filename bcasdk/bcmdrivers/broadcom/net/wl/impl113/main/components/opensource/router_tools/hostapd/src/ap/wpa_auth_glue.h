/*
 * hostapd / WPA authenticator glue code
 * Copyright (c) 2002-2009, Jouni Malinen <j@w1.fi>
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#ifndef WPA_AUTH_GLUE_H
#define WPA_AUTH_GLUE_H

int hostapd_setup_wpa(struct hostapd_data *hapd);
void hostapd_reconfig_wpa(struct hostapd_data *hapd);
void hostapd_deinit_wpa(struct hostapd_data *hapd);
#ifdef CONFIG_DRIVER_BRCM
void hostapd_rrb_receive(void *ctx, const u8 *src_addr, const u8 *buf, size_t len);
#if defined(CONFIG_IEEE80211R_AP)
int hostapd_setup_rrb_sock(struct hostapd_data *hapd);
#endif /* CONFIG_IEEE80211R_AP */
#endif /* CONFIG_DRIVER_BRCM */

#endif /* WPA_AUTH_GLUE_H */
