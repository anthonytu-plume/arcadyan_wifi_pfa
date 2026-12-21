#ifndef _be_uhr_brcm_h_
#define _be_uhr_brcm_h_

#include "includes.h"
#include "common.h"
#include "common/wpa_common.h"

#define RRB_PACKET_FRAME_TYPE		1
#define RRB_LINK_RECFG_RQST		0
#define RRB_LINK_RECFG_RESP		1
#define RRB_SMD_PTK_BROADCAST		2
#define RRB_MSG				3
#define RRB_DRAIN_PKT_DURING_EXEC	4
#define RRB_UHR_CTX_TRANSFER		5
#define RRB_UHR_UNIFIED_MSG		6
#define RRB_MLO_GTK_INFO		7
#define RRB_PER_AP_MLD_EXEC_MIC	8   /* Target AP -> Current AP: exec-request expected MIC */

/*
 * Trailing extension carried after an RRB_LINK_RECFG_RQST (ST prep request)
 * payload, tagged by a leading type byte so the target AP knows how to
 * parse it:
 *   UHR_LINK_RECFG_EXT_SMD_KDK - Per-AP MLD PTK mode: SMD_KDK + akmp +
 *     pairwise, used by the target AP to derive a fresh PTK_target via DH
 *     exchange (see uhr_per_ap_mld_ptk_process()).
 *   UHR_LINK_RECFG_EXT_PTK - Per-SMD PTK mode: the existing PTK (same key
 *     reused across the SMD, no fresh derivation) + pairwise cipher, for
 *     the target AP to install as-is once ST preparation succeeds.
 */
#define UHR_LINK_RECFG_EXT_SMD_KDK	0
#define UHR_LINK_RECFG_EXT_PTK		1

/*
 * IS_UHR_RRB_PACKET_TYPE - true when packet_type belongs to the UHR set.
 *
 * Routing MUST NOT use payload[0] != WLAN_ACTION_FT because UHR payloads
 * are AES-SIV encrypted when uhr_rrb_key is set, making the first byte an
 * unpredictable SIV tag byte.  Use the plaintext packet_type field from
 * the rrb_frame header instead.
 *
 * Note: RRB_UHR_UNIFIED_MSG == 6 == WLAN_ACTION_FT, so a payload-byte
 * check would always misroute those frames to wpa_ft_rrb_rx().
 */
#define IS_UHR_RRB_PACKET_TYPE(pt) \
	((pt) == RRB_LINK_RECFG_RQST || \
	 (pt) == RRB_LINK_RECFG_RESP || \
	 (pt) == RRB_SMD_PTK_BROADCAST || \
	 (pt) == RRB_MSG || \
	 (pt) == RRB_DRAIN_PKT_DURING_EXEC || \
	 (pt) == RRB_UHR_CTX_TRANSFER || \
	 (pt) == RRB_UHR_UNIFIED_MSG || \
	 (pt) == RRB_MLO_GTK_INFO || \
	 (pt) == RRB_PER_AP_MLD_EXEC_MIC)

/*
 * AES-SIV key length for UHR inter-AP RRB encryption.
 * Must match uhr_rrb_key[] in hostapd_bss_config.
 * Configure via "uhr_rrb_key=<64 hex digits>" in hostapd.conf.
 * When set, all UHR RRB payloads are encrypted with AES-SIV-256
 * and authenticated with (src_addr || packet_type) as additional data.
 */
#define UHR_RRB_KEY_LEN  32

/*
 * Maximum Common Info field length in a Reconfiguration MLE (802.11bn):
 *   Length(1) + MLD-MAC(6) + EML-Cap(2) + MLD-Cap(2) + Ext-MLD-Cap(2) +
 *   Target-AP-MLD(6) = 19.  Use 20 as a conservative upper bound.
 */
#define MAX_BYTES_ML_DATA_IN_RECONFIG_IE	20
#ifdef _MSC_VER
#pragma pack(push, 1)
#endif /* _MSC_VER */

/* IEEE Std 802.11r-2008, 11A.10.3 - Remote request/response frame definition
 */
struct rrb_frame {
	u8 frame_type; /* RRB_PACKET_FRAME_TYPE_FT */
	u8 packet_type; /* REQUEST/RESPONSE */
	le16 action_length; /* little endian length of action_frame */
	u8 ap_address[ETH_ALEN];
	u8 sta_address[ETH_ALEN];
	/*
	 * Followed by action_length bytes of FT Action frame (from Category
	 * field to the end of Action Frame body.
	 */
} STRUCT_PACKED;

typedef struct link_recfg_rqst {
	u8	version;
	u8	rqst_type;			/* preparation, execution */
	u8	curr_ap_addr[ETH_ALEN];
	u8	client_addr[ETH_ALEN];	/* client's mld address */
	u16	data_len;
	u8	data[];
} __attribute__ ((__packed__)) link_recfg_rqst_t;

typedef struct link_recfg_resp {
	u8	version;
	u8	rqst_type;			/* preparation, execution */
	u8	curr_ap_addr[ETH_ALEN];
	u8	client_addr[ETH_ALEN];	/* client's mld address */
	u16	data_len;
	u8	data[];
} __attribute__ ((__packed__)) link_recfg_resp_t;

/* SMD BSS Transition - PTK Broadcast Frame
 * Broadcast PTK from current AP to target AP via RRB.
 * SMD Identifier is 6 bytes (48-bit MAC address format) per IEEE 802.11be spec.
 * The entire payload is AES-SIV encrypted when uhr_rrb_key is configured.
 * Current AP, Target AP, and Client addresses are in RRB/L2 headers, not payload.
 */

typedef struct smd_ptk_broadcast {
	u8	smd_id[SMD_ID_LEN];		/* SMD identifier (6 bytes) */
	u8	reserved[2];			/* Padding for alignment */
	/*
	 * Followed by complete PTK structure (struct wpa_ptk):
	 * Contains KCK, KEK, TK, KDK and their lengths
	 */
	u8	ptk_data[];
} __attribute__ ((__packed__)) smd_ptk_broadcast_t;

/*
 * RRB MLO GTK Info - Per-link group key data sent to peer AP.
 * One entry per affiliated link of the sender's MLD.
 *
 * Fields match IEEE 802.11be-2024 KDE formats:
 *   MLO GTK KDE  (Fig 12-50d): Key ID + PN(6) + LinkID + GTK
 *   MLO IGTK KDE (Fig 12-50e): Key ID + IPN(6) + LinkID + IGTK
 *   MLO BIGTK KDE(Fig 12-50f): Key ID + BIPN(6)+ LinkID + BIGTK
 */
#define RRB_MLO_GTK_MAX_LEN	32
#define RRB_MLO_IGTK_MAX_LEN	32
#define RRB_MLO_PN_LEN		6

typedef struct rrb_mlo_link_gtk_info {
	u8	link_id;
	/* GTK group */
	u8	gtk_idx;
	u8	gtk_len;
	u8	pn[RRB_MLO_PN_LEN];	/* GTK PN / RSC */
	u8	gtk[RRB_MLO_GTK_MAX_LEN];
	/* IGTK group */
	u8	igtk_idx;
	u8	igtk_len;
	u8	ipn[RRB_MLO_PN_LEN];	/* IGTK IPN */
	u8	igtk[RRB_MLO_IGTK_MAX_LEN];
	/* BIGTK group */
	u8	bigtk_idx;
	u8	bigtk_len;
	u8	bipn[RRB_MLO_PN_LEN];	/* BIGTK BIPN */
	u8	bigtk[RRB_MLO_IGTK_MAX_LEN];
} __attribute__ ((__packed__)) rrb_mlo_link_gtk_info_t;

typedef struct rrb_mlo_gtk_info {
	u8	sta_mld_addr[ETH_ALEN];
	u8	num_links;
	u8	reserved;
	/*
	 * Followed by num_links instances of
	 * rrb_mlo_link_gtk_info_t
	 */
	u8	data[];
} __attribute__ ((__packed__)) rrb_mlo_gtk_info_t;

/* Per-AP MLD PTK iovar constants (all sizes in bytes) */
#define UHR_PER_AP_MLD_NONCE_LEN 32  /* Per-AP MLD PTK Nonce element value length (WPA nonce size, NOT the base-standard FILS nonce size) */
#define UHR_DH_PUBKEY_MAX_LEN   132 /* Max EC public key, X||Y no 0x04 prefix
				     * (P-521: 66+66). Must match
				     * per_ap_mld_dh_pubkey[] in wpa_auth_i.h. */
#define UHR_KCK_MAX_LEN         32  /* Max KCK length */
#define UHR_MIC_MAX_LEN         32  /* Max MIC length (SHA-256) */

/*
 * Both the ST prep-response MIC (built by hostapd) and the ST exec-request
 * MIC (built by the non-AP STA, validated by the AP driver) use the standard
 * MIC element defined in IEEE 802.11-REVmf Section 9.4.2.117:
 *   EID = 140 (WLAN_EID_MIC)  -  no EID_EXT byte.
 *   Format: [EID=140][Len=mic_len][mic_bytes...]
 * Per Table 9-658bd (ST prep response, order 15) and Table 9-658bb
 * (ST exec request, order 10) of P802.11bn D1.4, the MIC element is present
 * when Per-AP MLD PTK mode is in use and the Status Code is SUCCESS.
 * Note: EID_EXT 155 = "SMD BSS Transition Parameters" and 156 = "Extended
 * Channel Usage" per Table 9-164  -  neither is a MIC element.
 */

/*
 * uhr_per_ap_mld_exec_mic_payload - Expected exec-request MIC for driver validation
 *
 * Sent as the payload of a UHR_MSG_TYPE_PER_AP_MLD_EXEC_MIC uhr_msg via
 * brcm_uhr_send_msg_to_dongle() to both the target AP's local driver and
 * (after RRB forwarding) the current AP's driver.
 * When the exec request arrives, the driver compares its MIC field against
 * exec_mic[] to validate the request without needing the KCK - the driver
 * never recomputes the HMAC, so the ANonce/SNonce inputs are not carried
 * here (hostapd uses them locally, from sm->per_ap_mld_anonce/snonce, only
 * to compute exec_mic below).
 *
 * MIC formula: HMAC-SHA256(PTK_target-KCK, AA || SPA || ANonce || SNonce)
 *   AA     = Target AP MLD address
 *   SPA    = STA MLD address
 *   ANonce = Target AP's 32-byte ANonce (from prep response)
 *   SNonce = STA's  32-byte SNonce (from prep request)
 */
typedef struct uhr_per_ap_mld_exec_mic_iovar {
	u8   sta_mld_addr[6];                      /* STA MLD address (SPA) */
	u8   target_ap_mld_addr[6];                /* Target AP MLD address (AA) */
	u8   exec_mic_len;                         /* exec_mic valid bytes */
	u8   exec_mic[UHR_MIC_MAX_LEN];            /* Pre-computed expected exec MIC */
} __attribute__((__packed__)) uhr_per_ap_mld_exec_mic_iovar_t;

/* UHR Event Subtypes */
enum uhr_event_subtype {
	UHR_EVENT_SHM_INIT_DONE	= 0,
	UHR_EVENT_SHM_FREED		= 1,
	UHR_EVENT_BATCH_READY		= 2,
	UHR_EVENT_BATCH_STOPPED		= 3,
	UHR_EVENT_LAST
};
/* Message Subtypes for UHR_MSG_TYPE_AP_REQUEST / AP_RESPONSE */
enum uhr_ap_msg_subtype {
	UHR_AP_MSG_GENERIC          = 0,
	UHR_AP_MSG_CAPABILITY_QUERY = 1,
	UHR_AP_MSG_STATUS_QUERY     = 2,
	UHR_AP_MSG_LAST
};

/* Memory barriers for ARM/x86 */
#if defined(__aarch64__)
#define smp_rmb()  __asm__ __volatile__("dmb ld" : : : "memory")
#define smp_wmb()  __asm__ __volatile__("dmb st" : : : "memory")
#elif defined(__arm__)
#define smp_rmb()  __asm__ __volatile__("dmb ish" : : : "memory")
#define smp_wmb()  __asm__ __volatile__("dmb ishst" : : : "memory")
#elif defined(__x86_64__) || defined(__i386__)
#define smp_rmb()  __asm__ __volatile__("lfence" : : : "memory")
#define smp_wmb()  __asm__ __volatile__("sfence" : : : "memory")
#else
#define smp_rmb()  __sync_synchronize()
#define smp_wmb()  __sync_synchronize()
#endif

/* SHM header info MUST BE SAME in kernel */
#define DHD_HOSTAPD_SHM_SIZE        (64 * 1024)
//#define DHD_HOSTAPD_SHM_SIZE        (16 * 1024)
//#define DHD_HOSTAPD_SHM_MAGIC       0x44484453  /* "DHDS" */
#define DHD_HOSTAPD_SHM_MAGIC       0x504b5453  /* "DHDS" */
#define DHD_HOSTAPD_SHM_VERSION     1

/* Message types */
#define DHD_HOSTAPD_MSG_EVENT       1
#define DHD_HOSTAPD_MSG_STA_INFO    2
#define DHD_HOSTAPD_MSG_DEBUG       3
#define DHD_HOSTAPD_MSG_STATS       4

#define PACKET_SIZE  2048   // Round 1500 up to 2048 for cache-line alignment
//#define RING_DEPTH   8      // 8 slots (Total 16KB, matching your 4-page allocation)
#define RING_DEPTH   ((DHD_HOSTAPD_SHM_SIZE)/(2 * 1024))
#define RING_MASK    (RING_DEPTH - 1)

struct packet_slot {
    u32 len;           // Actual bytes used (e.g., 1460)
    u32 status;        // Ready/Busy flags
    u8  data[PACKET_SIZE];
};

/* Shared Memory Header */
typedef struct dhd_hostapd_shm_hdr {
	u32  magic;
	u32  version;
	u32  size;
	volatile u32 wr_idx;
	volatile u32 rd_idx;
	u32  overflow_cnt;
	u32  msg_cnt;
	u32  reserved[8];
	struct packet_slot      slots[RING_DEPTH];
} dhd_hostapd_shm_hdr_t;

/* Message Header */
typedef struct dhd_hostapd_msg_hdr {
	uint16_t  msg_len;
	uint16_t  msg_type;
	u32  timestamp;
} dhd_hostapd_msg_hdr_t;

/* Consumer context */
typedef struct hostapd_shm_consumer {
	void *shm_base;
	dhd_hostapd_shm_hdr_t *hdr;
	u8 *data_buf;
	u32 data_size;
	int fd;
	bool initialized;
	u8 *pkt_buffer;  /* 2KB malloc buffer for packet processing */
	struct hostapd_data *hapd;
} hostapd_shm_consumer_t;

int hostapd_setup_be_uhr_conf(struct hostapd_data *hapd);
void hostapd_deinit_be_uhr_conf(struct hostapd_data *hapd);
int ieee802_11_rx_protected_uhr_frame(struct hostapd_data *hapd,
	struct sta_info *sta, const struct ieee80211_mgmt *mgmt, size_t len);
int brcm_hndl_uhr_ctx_transfer(struct hostapd_data *hapd,
	const struct ieee80211_mgmt *mgmt, size_t len);
int
uhr_rrb_recv(struct hostapd_data *hapd, const u8 *src_addr, const u8 *data,
	size_t data_len);

/* SMD BSS Transition PTK Broadcast Functions - Simple, no security */
int be_uhr_smd_broadcast_ptk(struct hostapd_data *hapd, struct sta_info *sta,
	const u8 *target_ap_addr);

int be_uhr_smd_install_received_ptk(struct hostapd_data *hapd,
	const u8 *sta_addr, const smd_ptk_broadcast_t *ptk_data,
	size_t data_len);

/* RRB Test Functions */
int be_uhr_send_rrb_msg(struct hostapd_data *hapd, const u8 *dst_addr,
	const u8 *data, size_t data_len);

int be_uhr_send_mlo_gtk_info(struct hostapd_data *hapd,
	const u8 *dst_addr, const u8 *sta_mld_addr);

/* Target-AP self-populate: push this MLD's own per-link group keys into its
 * own driver (via WL_UHR_CMD_SBT_MLO_GTK_INFO) so they land in the ST exec
 * response when this AP is itself the target of an on-air ST transition. */
int be_uhr_populate_own_mlo_gtk_to_driver(struct hostapd_data *hapd,
	const u8 *sta_mld_addr);

int hostapd_shm_consumer_poll(hostapd_shm_consumer_t *ctx);

int hostapd_shm_consumer_init(struct hostapd_data *hapd, hostapd_shm_consumer_t *ctx,
	const char *shm_path);

/* UHR NL80211 Event Handlers */
void brcm_uhr_event_shm_init_done(struct hostapd_data *hapd);
void brcm_uhr_event_shm_freed(struct hostapd_data *hapd);
void brcm_uhr_event_batch_ready(struct hostapd_data *hapd, u32 flowid, u32 pkt_count);
void brcm_uhr_event_batch_stopped(struct hostapd_data *hapd, u32 flowid, u32 pkt_count);
void brcm_handle_uhr_vendor_event(struct hostapd_data *hapd, const u8 *data, size_t len);

/* UHR Inter-AP message routing */
void brcm_uhr_handle_incoming_peer_msg(struct hostapd_data *hapd, void *data);

#ifdef CONFIG_DRIVER_BRCM_UHR
/* MAPC security negotiation relay (37.15.1.3) */
int brcm_uhr_mapc_send_auth_body(struct hostapd_data *hapd, const u8 *peer_addr,
	const u8 *body, size_t body_len);
int brcm_uhr_mapc_install_ptk(struct hostapd_data *hapd, const u8 *spa,
	const u8 *aa, u16 cipher, const u8 *tk, size_t tk_len);
int brcm_uhr_mapc_set_local_rsne(struct hostapd_data *hapd, const u8 *rsne,
	size_t rsne_len, const u8 *rsnxe, size_t rsnxe_len);
#endif /* CONFIG_DRIVER_BRCM_UHR */

#endif /* _be_uhr_brcm_h_ */
