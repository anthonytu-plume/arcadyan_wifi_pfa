/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <linux/if_packet.h>
#include <ctype.h>

#include <amxc/amxc_macros.h>
#include <amxc/amxc.h>

#include "wifi_main.h"
#include "wifi_diagnostic.h"
#include "keys.h"
#include "debug.h"
#include <amxutils/amx_utils.h>

#include <ethernet.h>
#include <netinet/in.h>
#include <bcmevent.h>
#include <bcmutils.h>
#include <wlioctl.h>
#include <bcmwifi_rspec.h>
#include <wlioctl_defs.h>
#include <bcmwifi_channels.h>
#include <bcmendian.h>
#include <802.11.h>
#include <wpa.h>

#define ESCAN_BSS_RESV_SIZE   1024
#define ESCAN_RECV_BUF_SIZE   4096
#define RATE_STR_BUF_SIZE     512
#define SEC_MODE_BUF_SIZE     64
#define ENC_MODE_BUF_SIZE     64
#define STD_BUF_SIZE          64

#define FULLPATH_DIAG         "WiFi.NeighboringWiFiDiagnostic."
#define FULLPATH_DIAG_RESULT  "WiFi.NeighboringWiFiDiagnostic.Result."

#define SECURITY_MODE_WEP      0x01
#define SECURITY_MODE_WPA_PSK  0x02
#define SECURITY_MODE_WPA      0x04
#define SECURITY_MODE_WPA2_PSK 0x08
#define SECURITY_MODE_WPA2     0x10

#define ENCRYPT_MODE_TKIP      0x01
#define ENCRYPT_MODE_AES       0x02

typedef struct {
    uint16 version;
    wpa_suite_mcast_t *mcast;
    wpa_suite_ucast_t *ucast;
    wpa_suite_auth_key_mgmt_t *akm;
} rsn_parse_info_t;

/* Structure to hold info of one scanned SSID, matching WiFi.NeighboringWiFiDiagnostic.Result */
typedef struct {
    amxc_llist_it_t it;
    char radio[64];
    char ssid[33];
    char bssid[ETHER_ADDR_LEN * 3];
    char mode[32];
    uint32_t channel;
    int32_t signal_strength;
    char security_mode[SEC_MODE_BUF_SIZE];
    char encryption_mode[ENC_MODE_BUF_SIZE];
    char operating_frequency_band[16];
    char supported_standards[STD_BUF_SIZE];
    char operating_standards[STD_BUF_SIZE];
    char operating_channel_bandwidth[16];
    uint32_t beacon_period;
    int32_t noise;
    char basic_data_transfer_rates[RATE_STR_BUF_SIZE];
    char supported_data_transfer_rates[RATE_STR_BUF_SIZE];
    uint32_t dtim_period;

    uint8 raw_bss[sizeof(wl_bss_info_t) + ESCAN_BSS_RESV_SIZE];
} diag_bss_info_t;

typedef struct {
    diagnostic_callback callback;
    int fd;
    void *priv;
    amxc_llist_t bss_list;
    bool scan_error;
} diagnostic_ctx_t;

static diagnostic_ctx_t s_diag_ctx = {
    .fd = -1,
};

static char *escape_ssid_to_printable(char *ssid_buf, int buf_len, uint8 *ssid, int ssid_len)
{
    int i, c;
    char *p = ssid_buf;

    memset(ssid_buf, 0, buf_len);

    for (i = 0; i < ssid_len; i++) {
        c = (int)ssid[i];
        if (c == '\\') {
            if (p - ssid_buf + 2 >= buf_len) {
                break;
            }
            *p++ = '\\';
            *p++ = '\\';
        } else if (isprint((unsigned char)c)) {
            if (p - ssid_buf + 1 >= buf_len) {
                break;
            }
            *p++ = (char)c;
        } else {
            if (p - ssid_buf + 4 >= buf_len) {
                break;
            }
            p += sprintf(p, "\\x%02X", c);
        }
    }
    *p = '\0';

    return ssid_buf;
}

static char *mac_addr_to_string(const struct ether_addr *n, char *buf)
{
    char *c = buf;
    int i;

    for (i = 0; i < ETHER_ADDR_LEN; i++) {
        if (i) {
            *c++ = ':';
        }
        c += sprintf(c, "%02X", n->octet[i] & 0xff);
    }
    return buf;
}

static const char *capmode2str(uint16 capability)
{
    capability &= (DOT11_CAP_ESS | DOT11_CAP_IBSS);

    if (capability == DOT11_CAP_ESS) {
        return "Infrastructure";
    } else if (capability == DOT11_CAP_IBSS) {
        return "AdHoc";
    }
    return "Unknown";
}

static void get_rates(uint8 *rates, uint count,
                      char *basic_buf, int b_len,
                      char *supported_buf, int s_len)
{
    uint is_first_basic = 1;
    uint is_first_supported = 1;
    char rate_str[8];
    uint i, r;
    bool b;

    if (basic_buf) {
        memset(basic_buf, 0, b_len);
    }
    if (supported_buf) {
        memset(supported_buf, 0, s_len);
    }

    for (i = 0; i < count; i++) {
        r = rates[i] & 0x7f;
        b = rates[i] & 0x80;

        if (r > WLC_MAXRATE || r == 0) {
            if (r == 0) {
                break;
            }
            continue;
        }

        snprintf(rate_str, sizeof(rate_str), "%d%s", (r / 2), (r % 2) ? ".5" : "");

        if (b && basic_buf) {
            if (!is_first_basic) {
                strncat(basic_buf, ",", b_len - strlen(basic_buf) - 1);
            }
            strncat(basic_buf, rate_str, b_len - strlen(basic_buf) - 1);
            is_first_basic = 0;
        }

        if (supported_buf) {
            if (!is_first_supported) {
                strncat(supported_buf, ",", s_len - strlen(supported_buf) - 1);
            }
            strncat(supported_buf, rate_str, s_len - strlen(supported_buf) - 1);
            is_first_supported = 0;
        }
    }
}

static void get_operating_standards(wl_bss_info_t *bi, char *buf, int buf_len)
{
    int off = 0;
    memset(buf, 0, buf_len);

    if (CHSPEC_IS2G(bi->chanspec)) {
        char supported_rate_buf[RATE_STR_BUF_SIZE] = {0};
        char *p = NULL, *p_last = NULL;

        get_rates(bi->rateset.rates, ntohl(bi->rateset.count), NULL, 0,
                  supported_rate_buf, sizeof(supported_rate_buf));
        for (p = strtok_r(supported_rate_buf, ",", &p_last);
             p && atoi(p) <= 11;
             p = strtok_r(NULL, ",", &p_last));

        off = snprintf(buf, buf_len, "%s", p ? "b,g" : "b");
    } else if (CHSPEC_IS6G(bi->chanspec)) {
        /* 6G has no legacy base — starts empty */
    } else {
        off = snprintf(buf, buf_len, "a");
    }

    struct { int cap; const char *tag; } caps[] = {
        { bi->n_cap   && !CHSPEC_IS6G(bi->chanspec), "n" },
        { bi->vht_cap && !CHSPEC_IS2G(bi->chanspec)
                      && !CHSPEC_IS6G(bi->chanspec), "ac" },
        { bi->he_cap,                                "ax" },
        { bi->eht_cap,                               "be" },
    };

    for (uint32_t i = 0; i < ARRAY_SIZE(caps); i++) {
        if (!caps[i].cap) {
            continue;
        }
        if (off > 0 && off < buf_len) {
            buf[off++] = ',';
        }
        off += snprintf(buf + off, buf_len - off, "%s", caps[i].tag);
    }
}

/* WPA Information Element (IE) parsing
 * A WPA IE (WPA Information Element) is a data structure embedded in 802.11 Wi-Fi
 * management frames (beacons, probe responses, association requests). It tells stations
 * what WPA security capabilities an access point supports.
 */
static bool is_wpa_ie(uint8 **wpaie, uint8 **tlvs, uint *tlvs_len)
{
    uint8 *ie = *wpaie;

    if ((ie[1] >= 6) && !memcmp(&ie[2], WPA_OUI "\x01", 4)) {
        return TRUE;
    }

    ie += ie[1] + 2;
    *tlvs_len -= (int)(ie - *tlvs);
    *tlvs = ie;

    return FALSE;
}

static uint8 *parse_tlvs(uint8 *tlv_buf, int buflen, uint key)
{
    uint8 *cp = tlv_buf;
    int totlen = buflen;

    while (totlen >= 2) {
        uint tag = *cp;
        int len = *(cp + 1);

        if ((tag == key) && (totlen >= (len + 2))) {
            return cp;
        }
        cp += (len + 2);
        totlen -= (len + 2);
    }
    return NULL;
}

static int rsn_ie_decode_suites(uint8 *rsn_buf, uint len, rsn_parse_info_t *rsn)
{
    uint16 count;

    memset(rsn, 0, sizeof(rsn_parse_info_t));

    if (len < sizeof(uint16)) {
        return -1;
    }
    rsn->version = ltoh16_ua(rsn_buf);
    len -= sizeof(uint16);
    rsn_buf += sizeof(uint16);

    if (len < sizeof(wpa_suite_mcast_t)) {
        return 0;
    }
    rsn->mcast = (wpa_suite_mcast_t *)rsn_buf;
    len -= sizeof(wpa_suite_mcast_t);
    rsn_buf += sizeof(wpa_suite_mcast_t);

    if (len < sizeof(uint16)) {
        return 0;
    }
    count = ltoh16_ua(rsn_buf);
    if (len < (sizeof(uint16) + count * sizeof(wpa_suite_t))) {
        return -1;
    }
    rsn->ucast = (wpa_suite_ucast_t *)rsn_buf;
    len -= (sizeof(uint16) + count * sizeof(wpa_suite_t));
    rsn_buf += (sizeof(uint16) + count * sizeof(wpa_suite_t));

    if (len < sizeof(uint16)) {
        return 0;
    }
    count = ltoh16_ua(rsn_buf);
    if (len < (sizeof(uint16) + count * sizeof(wpa_suite_t))) {
        return -1;
    }
    rsn->akm = (wpa_suite_auth_key_mgmt_t *)rsn_buf;
    len -= (sizeof(uint16) + count * sizeof(wpa_suite_t));
    rsn_buf += (sizeof(uint16) + count * sizeof(wpa_suite_t));

    return 0;
}

static void rsn_ie_dump(bcm_tlv_t *ie, int *sec_mode, int *enc_mode)
{
    int i;
    int rsn;
    wpa_ie_fixed_t *wpa = NULL;
    rsn_parse_info_t rsn_info;
    wpa_suite_t *suite;
    uint8 std_oui[3];
    int unicast_count = 0;
    int akm_count = 0;
    int err;

    if (ie->id == DOT11_MNG_RSN_ID) {
        rsn = TRUE;
        memcpy(std_oui, WPA2_OUI, WPA_OUI_LEN);
        err = rsn_ie_decode_suites(ie->data, ie->len, &rsn_info);
    } else {
        rsn = FALSE;
        memcpy(std_oui, WPA_OUI, WPA_OUI_LEN);
        wpa = (wpa_ie_fixed_t *)ie;
        err = rsn_ie_decode_suites((uint8 *)&wpa->version,
                                   wpa->length - WPA_IE_OUITYPE_LEN, &rsn_info);
    }

    if (err || rsn_info.version != WPA_VERSION) {
        return;
    }

    if (rsn_info.ucast) {
        unicast_count = ltoh16_ua(&rsn_info.ucast->count);
        for (i = 0; i < unicast_count; i++) {
            suite = &rsn_info.ucast->list[i];
            if (!memcmp(suite->oui, std_oui, 3)) {
                switch (suite->type) {
                case WPA_CIPHER_NONE:
                    break;
                case WPA_CIPHER_WEP_40:
                case WPA_CIPHER_WEP_104:
                    *sec_mode |= SECURITY_MODE_WEP;
                    break;
                case WPA_CIPHER_TKIP:
                    *enc_mode |= ENCRYPT_MODE_TKIP;
                    break;
                case WPA_CIPHER_AES_OCB:
                case WPA_CIPHER_AES_CCM:
                case WPA_CIPHER_AES_GCM:
                case WPA_CIPHER_AES_GCM256:
                    *enc_mode |= ENCRYPT_MODE_AES;
                    break;
                default:
                    break;
                }
            }
        }
    }

    if (rsn_info.akm) {
        akm_count = ltoh16_ua(&rsn_info.akm->count);
        for (i = 0; i < akm_count; i++) {
            suite = &rsn_info.akm->list[i];
            if (!memcmp(suite->oui, std_oui, 3)) {
                switch (suite->type) {
                case RSN_AKM_NONE:
                    break;
                case RSN_AKM_UNSPECIFIED:
                    *sec_mode |= rsn ? SECURITY_MODE_WPA2 : SECURITY_MODE_WPA;
                    break;
                case RSN_AKM_PSK:
                    *sec_mode |= rsn ? SECURITY_MODE_WPA2_PSK : SECURITY_MODE_WPA_PSK;
                    break;
                default:
                    break;
                }
            }
        }
    }
}

static void dump_wpa_rsn_ies(uint8 *cp, uint len,
                             char *sec_mode_buf, int sec_len,
                             char *enc_mode_buf, int enc_len)
{
    uint8 *parse = cp;
    uint parse_len = len;
    uint8 *wpaie;
    uint8 *rsnie;
    int security_mode = 0;
    int encryption_mode = 0;
    uint8 is_first_encrypt = 1;

    while ((wpaie = parse_tlvs(parse, parse_len, DOT11_MNG_WPA_ID))) {
        if (is_wpa_ie(&wpaie, &parse, &parse_len)) {
            break;
        }
    }

    if (wpaie) {
        rsn_ie_dump((bcm_tlv_t *)wpaie, &security_mode, &encryption_mode);
    }

    rsnie = parse_tlvs(cp, len, DOT11_MNG_RSN_ID);
    if (rsnie) {
        rsn_ie_dump((bcm_tlv_t *)rsnie, &security_mode, &encryption_mode);
    }

    memset(sec_mode_buf, 0, sec_len);
    memset(enc_mode_buf, 0, enc_len);

    if (security_mode & SECURITY_MODE_WPA_PSK) {
        strncpy(sec_mode_buf,
                (security_mode & SECURITY_MODE_WPA2_PSK) ? "WPA-WPA2" : "WPA",
                sec_len - 1);
    } else if (security_mode & SECURITY_MODE_WPA2_PSK) {
        strncpy(sec_mode_buf, "WPA2", sec_len - 1);
    } else if (security_mode & SECURITY_MODE_WPA) {
        strncpy(sec_mode_buf,
                (security_mode & SECURITY_MODE_WPA2) ? "WPA-WPA2-Enterprise" : "WPA-Enterprise",
                sec_len - 1);
    } else if (security_mode & SECURITY_MODE_WPA2) {
        strncpy(sec_mode_buf, "WPA2-Enterprise", sec_len - 1);
    } else if (security_mode & SECURITY_MODE_WEP) {
        strncpy(sec_mode_buf, "WEP", sec_len - 1);
    } else {
        strncpy(sec_mode_buf, "None", sec_len - 1);
    }

    if (encryption_mode & ENCRYPT_MODE_TKIP) {
        strncpy(enc_mode_buf, "TKIP", enc_len - 1);
        is_first_encrypt = 0;
    }

    if (encryption_mode & ENCRYPT_MODE_AES) {
        if (!is_first_encrypt) {
            strncat(enc_mode_buf, ",", enc_len - strlen(enc_mode_buf) - 1);
        }
        strncat(enc_mode_buf, "AES", enc_len - strlen(enc_mode_buf) - 1);
    }
}

static const char *chanspec_to_bw_str(chanspec_t chanspec)
{
    if (CHSPEC_IS320(chanspec)) {
        return "320MHz";
    } else if (CHSPEC_IS160(chanspec)) {
        return "160MHz";
    } else if (CHSPEC_IS80(chanspec)) {
        return "80MHz";
    } else if (CHSPEC_IS40(chanspec)) {
        return "40MHz";
    } else if (CHSPEC_IS20(chanspec)) {
        return "20MHz";
    }
    return "10MHz";
}

static diag_bss_info_t *diag_bss_info_create(void)
{
    diag_bss_info_t *info = calloc(1, sizeof(diag_bss_info_t));

    when_null_trace(info, exit, ERROR, "Failed to allocate diag_bss_info_t");
    amxc_llist_it_init(&info->it);
exit:
    return info;
}

static void diag_bss_info_destroy(amxc_llist_it_t *it)
{
    diag_bss_info_t *info = amxc_container_of(it, diag_bss_info_t, it);
    free(info);
}

static void diag_bss_list_clean(amxc_llist_t *list)
{
    amxc_llist_clean(list, diag_bss_info_destroy);
}

static void populate_bss_fields(diag_bss_info_t *info, wl_bss_info_t *bi, const char *radio_name)
{
    char ssid_buf[33];
    char mac_str[ETHER_ADDR_LEN * 3];

    memcpy(info->raw_bss, bi, (bi->length <= sizeof(info->raw_bss)) ? bi->length : sizeof(info->raw_bss));

    if (!string_is_empty(radio_name)) {
        strncpy(info->radio, radio_name, sizeof(info->radio) - 1);
    }
    strncpy(info->ssid, escape_ssid_to_printable(ssid_buf, sizeof(ssid_buf), bi->SSID, bi->SSID_len), sizeof(info->ssid) - 1);
    strncpy(info->bssid, mac_addr_to_string(&bi->BSSID, mac_str), sizeof(info->bssid) - 1);
    strncpy(info->mode, capmode2str(bi->capability), sizeof(info->mode) - 1);

    info->channel = CHSPEC_CHANNEL(bi->chanspec);
    info->signal_strength = bi->RSSI;

    dump_wpa_rsn_ies((uint8 *)(((uint8 *)bi) + bi->ie_offset), bi->ie_length,
                     info->security_mode, sizeof(info->security_mode),
                     info->encryption_mode, sizeof(info->encryption_mode));

    snprintf(info->operating_frequency_band, sizeof(info->operating_frequency_band),
             "%s", CHSPEC_IS2G(bi->chanspec) ? "2.4GHz" :
             CHSPEC_IS6G(bi->chanspec) ? "6GHz" : "5GHz");

    get_operating_standards(bi, info->supported_standards, sizeof(info->supported_standards));
    strncpy(info->operating_standards, info->supported_standards, sizeof(info->operating_standards) - 1);

    strncpy(info->operating_channel_bandwidth, chanspec_to_bw_str(bi->chanspec),
            sizeof(info->operating_channel_bandwidth) - 1);

    info->beacon_period = bi->beacon_period;
    info->noise = bi->phy_noise;

    /* rateset.count is a uint32 in dongle byte order (see wlc.c wlc_bss_info_to_wl_bss_info()),
     * must use ntohl() to convert, consistent with get_operating_standards() above.
     */
    get_rates(bi->rateset.rates, ntohl(bi->rateset.count),
              info->basic_data_transfer_rates, sizeof(info->basic_data_transfer_rates),
              info->supported_data_transfer_rates, sizeof(info->supported_data_transfer_rates));

    info->dtim_period = bi->dtim_period;
}

/*
 * Update existing entry or add new one. Deduplication based on BSSID + band + SSID,
 * with RSSI preference logic matching wlDiagnostic.c updateBssInfo().
 */
static void update_bss_info(amxc_llist_t *list, wl_bss_info_t *bi, const char *radio_name)
{
    diag_bss_info_t *entry = NULL;
    diag_bss_info_t *found = NULL;

    amxc_llist_for_each(it, list) {
        entry = amxc_container_of(it, diag_bss_info_t, it);
        wl_bss_info_t *existing = (wl_bss_info_t *)entry->raw_bss;

        if (memcmp(bi->BSSID.octet, existing->BSSID.octet, ETHER_ADDR_LEN) ||
            CHSPEC_BAND(bi->chanspec) != CHSPEC_BAND(existing->chanspec) ||
            bi->SSID_len != existing->SSID_len ||
            memcmp(bi->SSID, existing->SSID, bi->SSID_len)) {
            continue;
        }

        found = entry;

        if (bi->RSSI == WLC_RSSI_INVALID) {
            return;
        } else if (existing->RSSI == WLC_RSSI_INVALID) {
            break;
        }

        if (!(bi->flags & WL_BSS_FLAGS_RSSI_ONCHANNEL) &&
            (existing->flags & WL_BSS_FLAGS_RSSI_ONCHANNEL)) {
            return;
        } else if ((bi->flags & WL_BSS_FLAGS_RSSI_ONCHANNEL) &&
                   !(existing->flags & WL_BSS_FLAGS_RSSI_ONCHANNEL)) {
            break;
        }

        if ((bi->flags & WL_BSS_FLAGS_FROM_BEACON) &&
            !(existing->flags & WL_BSS_FLAGS_FROM_BEACON)) {
            return;
        } else if (!(bi->flags & WL_BSS_FLAGS_FROM_BEACON) &&
                   (existing->flags & WL_BSS_FLAGS_FROM_BEACON)) {
            break;
        }

        if (bi->RSSI <= existing->RSSI) {
            return;
        }
        break;
    }

    if (found) {
        populate_bss_fields(found, bi, NULL);
        return;
    }

    diag_bss_info_t *new_entry = diag_bss_info_create();
    when_null(new_entry, exit);
    populate_bss_fields(new_entry, bi, radio_name);
    amxc_llist_append(list, &new_entry->it);
exit:
    return;
}

static int dm_set_diag_state(const char *state)
{
    amxd_dm_t *dm = wifi_get_dm();
    amxd_object_t *diag_obj = NULL;
    int rc = -1;

    when_null_trace(dm, exit, ERROR, "DM not initialized");

    diag_obj = amxd_dm_findf(dm, "%s", FULLPATH_DIAG);
    when_null_trace(diag_obj, exit, ERROR, "Cannot find %s", FULLPATH_DIAG);

    amxc_var_t *var = (amxc_var_t *)amxd_object_get_param_value(diag_obj, "DiagnosticsState");
    when_null_trace(var, exit, ERROR, "Failed to get DiagnosticsState param");
    amxc_var_set(cstring_t, var, state);
    rc = 0;

exit:
    return rc;
}

static amxd_status_t dm_delete_result_instances(void)
{
    amxd_status_t status = amxd_status_ok;
    amxd_object_t *inst = NULL;
    amxd_dm_t *dm = wifi_get_dm();
    amxd_object_t *result_tmpl = NULL;
    amxd_trans_t transaction;

    amxd_trans_init(&transaction);

    when_null_trace(dm, exit, ERROR, "DM not initialized");

    result_tmpl = amxd_dm_findf(dm, "%s", FULLPATH_DIAG_RESULT);
    when_null_trace(result_tmpl, exit, ERROR, "Cannot find %s", FULLPATH_DIAG_RESULT);

    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&transaction, result_tmpl);

    amxd_object_for_each(instance, result_it, result_tmpl) {
        inst = amxc_container_of(result_it, amxd_object_t, it);
        status = amxd_trans_del_inst(&transaction, amxd_object_get_index(inst), NULL);
        if (status != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Failed to queue delete for Result instance %u: %d",
                             amxd_object_get_index(inst), status);
            goto exit;
        }
    }

    status = amxd_trans_apply(&transaction, dm);

exit:
    amxd_trans_clean(&transaction);
    return status;
}

static int get_radio_fullpath_from_name(const char *radio_name, amxc_string_t *str_fullpath)
{
    amxd_dm_t *dm = wifi_get_dm();
    amxd_object_t *radio_inst = NULL;
    char *fullpath = NULL;
    int rc = -1;

    when_null(dm, exit);
    when_true(string_is_empty(radio_name), exit);
    when_null(str_fullpath, exit);

    radio_inst = amxd_dm_findf(dm, "%s[Name == '%s'].", FULLPATH_RADIO, radio_name);
    when_null_trace(radio_inst, exit, ERROR, "Cannot find radio instance for name: %s", radio_name);
    fullpath = amxd_object_get_path(radio_inst, AMXD_OBJECT_INDEXED);
    when_null(fullpath, exit);
    amxc_string_setf(str_fullpath, "%s%s", PREFIX_DEVICE, fullpath);
    rc = 0;

exit:
    if (fullpath) {
        free(fullpath);
    }
    return rc;
}

static void build_bss_params(const diag_bss_info_t *info, amxc_var_t *params)
{
    amxc_string_t str_fullpath;
    amxc_string_init(&str_fullpath, 32);

    amxc_var_init(params);
    amxc_var_set_type(params, AMXC_VAR_ID_HTABLE);
    if (get_radio_fullpath_from_name(info->radio, &str_fullpath) == 0) {
        amxc_var_add_key(cstring_t, params, "Radio", amxc_string_get(&str_fullpath, 0));
    }
    amxc_var_add_key(cstring_t, params, "SSID", info->ssid);
    amxc_var_add_key(cstring_t, params, "BSSID", info->bssid);
    amxc_var_add_key(cstring_t, params, "Mode", info->mode);
    amxc_var_add_key(uint32_t, params, "Channel", info->channel);
    amxc_var_add_key(int32_t, params, "SignalStrength", info->signal_strength);
    amxc_var_add_key(cstring_t, params, "SecurityModeEnabled", info->security_mode);
    amxc_var_add_key(cstring_t, params, "EncryptionMode", info->encryption_mode);
    amxc_var_add_key(cstring_t, params, "OperatingFrequencyBand", info->operating_frequency_band);
    amxc_var_add_key(cstring_t, params, "SupportedStandards", info->supported_standards);
    amxc_var_add_key(cstring_t, params, "OperatingStandards", info->operating_standards);
    amxc_var_add_key(cstring_t, params, "OperatingChannelBandwidth", info->operating_channel_bandwidth);
    amxc_var_add_key(uint32_t, params, "BeaconPeriod", info->beacon_period);
    amxc_var_add_key(int32_t, params, "Noise", info->noise);
    amxc_var_add_key(cstring_t, params, "BasicDataTransferRates", info->basic_data_transfer_rates);
    amxc_var_add_key(cstring_t, params, "SupportedDataTransferRates", info->supported_data_transfer_rates);
    amxc_var_add_key(uint32_t, params, "DTIMPeriod", info->dtim_period);

    amxc_string_clean(&str_fullpath);
}

static int dm_add_result_instances(amxc_llist_t *bss_list, amxc_var_t *result_var)
{
    amxd_dm_t *dm = wifi_get_dm();
    amxd_object_t *result_tmpl = NULL;
    int count = -1;

    when_null_trace(dm, exit, ERROR, "DM not initialized");

    result_tmpl = amxd_dm_findf(dm, "%s", FULLPATH_DIAG_RESULT);
    when_null_trace(result_tmpl, exit, ERROR, "Cannot find %s", FULLPATH_DIAG_RESULT);

    count = 0;

    amxc_var_set_type(result_var, AMXC_VAR_ID_LIST);

    amxc_llist_for_each(it, bss_list) {
        diag_bss_info_t *info = amxc_container_of(it, diag_bss_info_t, it);
        amxc_var_t params;
        amxd_status_t status;

        build_bss_params(info, &params);

        status = amxutil_object_add_instance(result_tmpl, 0, &params, dm);
        if (status != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Failed to add Result instance for SSID %s: %d",
                             info->ssid, status);
            amxc_var_clean(&params);
            continue;
        }

        amxc_var_t *entry = amxc_var_add(amxc_htable_t, result_var, NULL);
        if (entry) {
            amxc_var_copy(entry, &params);
        }

        amxc_var_clean(&params);
        count++;
    }

    SAH_TRACEZ_INFO(ME, "Added %d Result instances", count);

exit:
    return count;
}

static void handle_scan_complete(void)
{
    amxc_var_t result;
    diagnostic_status_t status;

    amxc_var_init(&result);

    if (s_diag_ctx.scan_error) {
        SAH_TRACEZ_ERROR(ME, "Scan completed with error");
        dm_set_diag_state("Error");
        status = DIAGNOSTIC_STATUS_ERROR;
    } else {
        int count = dm_add_result_instances(&s_diag_ctx.bss_list, &result);
        if (count < 0) {
            dm_set_diag_state("Error");
            status = DIAGNOSTIC_STATUS_ERROR;
        } else {
            dm_set_diag_state("Complete");
            status = DIAGNOSTIC_STATUS_COMPLETE;
        }
    }

    if (s_diag_ctx.callback) {
        s_diag_ctx.callback(status,
                            (status == DIAGNOSTIC_STATUS_COMPLETE) ? &result : NULL,
                            s_diag_ctx.priv);
    }

    amxc_var_clean(&result);

    wifi_diagnostic_stop();
}

static int open_event_socket(void)
{
    struct sockaddr_ll sll;
    int fd;

    fd = socket(PF_PACKET, SOCK_RAW, htons(ETHER_TYPE_BRCM));
    when_true_trace(fd < 0, exit, ERROR, "Cannot create socket: %s", strerror(errno));

    memset(&sll, 0, sizeof(sll));
    sll.sll_family = AF_PACKET;
    sll.sll_protocol = htons(ETHER_TYPE_BRCM);
    if (bind(fd, (struct sockaddr *)&sll, sizeof(sll)) < 0) {
        SAH_TRACEZ_ERROR(ME, "Cannot bind socket: %s", strerror(errno));
        close(fd);
        fd = -1;
    }

exit:
    return fd;
}

/* Key characteristics of escan(event-driven scan):
 * Event-driven results —
 *     Instead of the driver buffering all scan results internally and
 *     the host polling for them, the driver sends scan results back to the host as asynchronous
 *     events (one event per BSS/AP found). This is more memory-efficient on the firmware side.
 * No firmware-side result buffering —
 *     With older scan methods, the firmware would store all discovered BSSes in a fixed-size buffer,
 *     which could overflow in dense environments. Escan pushes each result to the host immediately,
 *     so the host is responsible for collecting and managing the list.
 * Partial results —
 *     Results arrive incrementally as the scan progresses across channels. A final "WLC_E_ESCAN_RESULT:SUCCESS"
 *     event signals that the scan is done. This allows the host to process results as they come in
 *     rather than waiting for the entire scan to finish.
 * Sync ID —
 *     Each escan is tagged with a sync_id so the host can correlate incoming result events with the
 *     specific scan request that triggered them, enabling multiple or overlapping scan operations
 *     to be distinguished.
 */
static void handle_escan_event(UNUSED int fd, UNUSED void *priv)
{
    char buf[ESCAN_RECV_BUF_SIZE];
    int bytes;
    bcm_event_t *pvt_data;
    uint32 evt_type;
    uint32 escan_event_status;
    wl_escan_result_t *escan_data = NULL;
    const char *radio_name = NULL;

    if (s_diag_ctx.fd < 0) {
        SAH_TRACEZ_ERROR(ME, "Invalid fd");
        s_diag_ctx.scan_error = true;
        goto error;
    }

    bytes = recv(s_diag_ctx.fd, buf, sizeof(buf), MSG_TRUNC);
    if (bytes <= 0) {
        SAH_TRACEZ_ERROR(ME, "recv error: %s", strerror(errno));
        s_diag_ctx.scan_error = true;
        goto error;
    } else if ((unsigned int)bytes > sizeof(buf)) {
        SAH_TRACEZ_ERROR(ME, "recv error: packet truncated (%d > %zu)",
                         bytes, sizeof(buf));
        s_diag_ctx.scan_error = true;
        goto error;
    }

    pvt_data = (bcm_event_t *)buf;
    evt_type = ntohl(pvt_data->event.event_type);
    radio_name = pvt_data->event.ifname;

    SAH_TRACEZ_INFO(ME, "Received brcm event(%d bytes), type: %d from radio: %s", bytes, evt_type, radio_name);

    switch (evt_type) {
    case WLC_E_SCAN_COMPLETE:
        SAH_TRACEZ_INFO(ME, "Event type: WLC_E_SCAN_COMPLETE");
        handle_scan_complete();
        break;

    case WLC_E_ESCAN_RESULT:
        escan_event_status = ntohl(pvt_data->event.status);
        escan_data = (wl_escan_result_t *)(pvt_data + 1);

        if (escan_event_status == WLC_E_STATUS_PARTIAL) {
            SAH_TRACEZ_INFO(ME, "Event type: WLC_E_ESCAN_RESULT, status: PARTIAL");
            wl_bss_info_t *bi = &escan_data->bss_info[0];
            update_bss_info(&s_diag_ctx.bss_list, bi, radio_name);
        } else if (escan_event_status == WLC_E_STATUS_SUCCESS) {
            /* The driver sends WLC_E_ESCAN_RESULT with WLC_E_STATUS_SUCCESS
             * (and bss_count = 0) to signal completion. It does NOT send
             * WLC_E_SCAN_COMPLETE.
             */
            SAH_TRACEZ_INFO(ME, "Event type: WLC_E_ESCAN_RESULT, status: SUCCESS");
            handle_scan_complete();
        } else {
            SAH_TRACEZ_ERROR(ME, "Event type: WLC_E_ESCAN_RESULT, status: %d, sync_id: %d",
                             escan_event_status, escan_data->sync_id);
            s_diag_ctx.scan_error = true;
            goto error;
        }
        break;

    default:
        break;
    }

    return;

error:
    handle_scan_complete();
    return;
}

static inline void reset_diag_ctx(void)
{
    s_diag_ctx.callback = NULL;
    s_diag_ctx.priv = NULL;
    s_diag_ctx.scan_error = false;
}

static void close_event_socket(void)
{
    if (s_diag_ctx.fd >= 0) {
        amxo_parser_t *parser = wifi_get_parser();
        if (parser) {
            amxo_connection_remove(parser, s_diag_ctx.fd);
        }
        close(s_diag_ctx.fd);
        s_diag_ctx.fd = -1;
    }
}

static inline int launch_escan_subprocess(const char *radio_name)
{
    char cmd[128];
    int rc;

    snprintf(cmd, sizeof(cmd), "wl -i %s escan -a 500", radio_name);
    rc = system(cmd);
    if (rc != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to start escan on %s (rc=%d)", radio_name, rc);
        return -1;
    }

    return 0;
}

static int start_diagnostic_scan(void)
{
    amxd_dm_t *dm = wifi_get_dm();
    amxd_object_t *radio_tmpl = NULL;
    amxd_object_t *radio_inst = NULL;
    const char *radio_name = NULL;
    int rc = -1;
    int scan_count = 0;

    when_null_trace(dm, exit, ERROR, "DM not initialized");

    radio_tmpl = amxd_dm_findf(dm, "%s", FULLPATH_RADIO);
    when_null(radio_tmpl, exit);

    amxd_object_iterate(instance, radio_it, radio_tmpl) {
        radio_inst = amxc_container_of(radio_it, amxd_object_t, it);
        radio_name = amxutil_object_get_string(radio_inst, PARAM_RADIO_NAME);
        if (string_is_empty(radio_name)) {
            continue;
        }

        if (launch_escan_subprocess(radio_name) != 0) {
            SAH_TRACEZ_ERROR(ME, "Failed to start event scan on %s", radio_name);
            continue;
        }
        scan_count++;
    }

    when_true_trace(scan_count == 0, exit, ERROR, "No radio scans started");
    rc = 0;
exit:
    return rc;
}

static bool wifi_diagnostic_is_active(void)
{
    return s_diag_ctx.fd >= 0;
}

int wifi_diagnostic_start(void *priv, diagnostic_callback callback)
{
    int rc = -1;
    amxo_parser_t *parser = wifi_get_parser();

    when_null(parser, exit);

    if (wifi_diagnostic_is_active()) {
        SAH_TRACEZ_WARNING(ME, "Scan already in progress, ignoring request");
        return -1;
    }

    s_diag_ctx.callback = callback;
    s_diag_ctx.priv = priv;
    s_diag_ctx.scan_error = false;

    /* Init the list to hold scanned SSIDs */
    amxc_llist_init(&s_diag_ctx.bss_list);

    s_diag_ctx.fd = open_event_socket();
    when_true_trace(s_diag_ctx.fd < 0, cleanup, ERROR, "Failed to open event socket");

    /* Add fd to main event loop */
    if (amxo_connection_add(parser, s_diag_ctx.fd, handle_escan_event,
                            NULL, AMXO_CUSTOM, NULL) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to add escan fd to event loop");
        goto cleanup;
    }

    dm_set_diag_state("Requested");
    dm_delete_result_instances();

    if (start_diagnostic_scan() != 0) {
        s_diag_ctx.scan_error = true;
        goto cleanup;
    }

    SAH_TRACEZ_INFO(ME, "Event scan started, listening on fd %d", s_diag_ctx.fd);
    return 0;

cleanup:
    handle_scan_complete();
exit:
    return rc;
}

int wifi_diagnostic_stop(void)
{
    close_event_socket();
    diag_bss_list_clean(&s_diag_ctx.bss_list);
    reset_diag_ctx();

    return 0;
}
