#ifndef _wpa_auth_brcm_h_
#define _wpa_auth_brcm_h_

#include "includes.h"
#include "common.h"
#include "wlioctl_common.h"	/* provides DOT11_MAX_KEY_SIZE */

/** PTK key maintained per SCB */
#define RSN_TEMP_ENCR_KEY_LEN 16
#define RSN_KCK_LENGTH	16
#define RSN_KEK_LENGTH	16
#define ETHER_ADDR_LEN	6
#define DHD_IOCTL_MAGIC 0x00444944

#define WLC_GET_VAR             262 /* get value of named variable */
#define WLC_SET_VAR             263 /* set named variable to value */
#define FALSE	0

typedef struct wpa_ptk_fbt {
	u8 kck[RSN_KCK_LENGTH]; /**< EAPOL-Key Key Confirmation Key (KCK) */
	u8 kek[RSN_KEK_LENGTH]; /**< EAPOL-Key Key Encryption Key (KEK) */
	u8 tk1[RSN_TEMP_ENCR_KEY_LEN]; /**< Temporal Key 1 (TK1) */
	u8 tk2[RSN_TEMP_ENCR_KEY_LEN]; /**< Temporal Key 2 (TK2) */
} wpa_ptk_fbt_t;

/** GTK key maintained per SCB */
typedef struct wpa_bcm_gtk {
	u32 idx;
	u32 key_len;
	u8  key[DOT11_MAX_KEY_SIZE];
} wpa_bcm_gtk_t;

#define WPA2_PMKID_LEN 16

/** FBT Auth Response Data structure */
typedef struct wlc_fbt_auth_resp {
	u8 macaddr[ETHER_ADDR_LEN]; /**< station mac address */
	u8 mldaddr[ETHER_ADDR_LEN]; /**< station mac address */
	u8 pmk_r1_name[WPA2_PMKID_LEN];
	wpa_ptk_fbt_t ptk; /**< pairwise key */
	wpa_bcm_gtk_t gtk; /**< group key */
	u32 ie_len;
	u8 status;  /**< Status of parsing FBT authentication
					Request in application
					*/
	u8 ies[1]; /**< IEs contains MDIE, RSNIE,
					FBTIE (ANonce, SNonce,R0KH-ID, R1KH-ID)
					*/
} wlc_fbt_auth_resp_t;

#ifdef CONFIG_PASN
int brcm_set_secure_ranging_ctx(struct hostapd_data *hapd,
				const u8 *own_addr, const u8 *peer_addr,
				u32 cipher, u8 tk_len, const u8 *tk,
				u8 ltf_keyseed_len,
				const u8 *ltf_keyseed,
				u8 kdk_len, const u8 *kdk);
#endif /* CONFIG_PASN */
void
brcm_build_ft_auth_resp_send(void *ctx, const u8 *addr,
	u16 status_code, const u8 *resp_ies, size_t resp_ie_len);
void brcm_add_ft_ds_sta(struct wpa_state_machine *sm,  const u8 *addr,
	const u8 *mld_addr, u16 status, u8 *resp_ies, size_t resp_ies_len);

extern int wl_ioctl(char *name, int cmd, void *buf, int len);
extern int wl_get_sta_aid(const char *ifname, const u8 *addr, u16 *aid);

#ifdef CONFIG_DRIVER_BRCM
/* Local mirrors of wl_wsec_key_t fields and flags (wlioctl.h not available in userspace) */
#define BRCM_DOT11_MAX_KEY_SIZE     32u
#define BRCM_WL_SOFT_KEY            (1u << 0) /* defer hardware programming */
#define BRCM_CRYPTO_ALGO_AES_CCM    4u
#define BRCM_CRYPTO_ALGO_AES_GCM    14u
#define BRCM_CRYPTO_ALGO_AES_CCM256 15u
#define BRCM_CRYPTO_ALGO_AES_GCM256 16u

typedef struct brcm_wsec_key {
	u32 index;
	u32 len;
	u8  data[BRCM_DOT11_MAX_KEY_SIZE];
	u32 pad_1[18];
	u32 algo;
	u32 flags;
	u32 pad_2[2];
	s32 pad_3;
	s32 iv_initialized;
	s32 pad_4;
	struct {
		u32 hi;
		u16 lo;
		u16 PAD;
	} rxiv;
	u32 pad_5[2];
	u8  ea[ETHER_ADDR_LEN];
	u16 classid;
	s8  link_id;
	u8  PAD2;
} brcm_wsec_key_t;

/*
 * Install the TK portion of sm->PTK as a software-only key (sw_only=true, after M3 Tx)
 * or upgrade it to a hardware key (sw_only=false, after M4 Rx).
 * Returns 0 on success, -1 on failure.
 */
int brcm_set_pairwise_tk_sw(struct wpa_state_machine *sm, bool sw_only);
#endif /* CONFIG_DRIVER_BRCM */

#endif /* _wpa_auth_brcm_h_ */
