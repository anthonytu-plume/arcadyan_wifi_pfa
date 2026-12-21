/*
 * QOS Management Application shared include file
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: qm_main.h $
 */

#ifndef _qm_main_h_
#define _qm_main_h_

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include <assert.h>
#include <typedefs.h>
#include <bcmnvram.h>
#include <bcmutils.h>
#include <bcmtimer.h>
#include <bcmendian.h>
#include <bcmparams.h>
#include <bcm_usched.h>
#include <bcmstdlib_s.h>

#include <shutils.h>
#include <wlioctl.h>
#include <wlutils.h>

#include <security_ipc.h>
#include <wlif_utils.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include "appeventd_wbd.h"

#include <syslog.h>
#include <signal.h>
#include <sys/wait.h>

/* IOCTL swapping mode for Big Endian host with Little Endian dongle. */
/* The below macros handle endian mis-matches between host and dongle. */
extern bool gg_swap; /* Swap variable set by wl_endian_probe */
#define htod32(i) (gg_swap ? bcmswap32(i) : (uint32)(i))
#define htod16(i) (gg_swap ? bcmswap16(i) : (uint16)(i))
#define dtoh32(i) (gg_swap ? bcmswap32(i) : (uint32)(i))
#define dtoh16(i) (gg_swap ? bcmswap16(i) : (uint16)(i))
#define dtoh64(i) (gg_swap ? bcmswap64(i) : (uint64)(i))

extern int qosmgmt_debug_level;

#define QOSMGMT_DEBUG_ERROR	0x0001
#define QOSMGMT_DEBUG_WARNING	0x0002
#define QOSMGMT_DEBUG_INFO	0x0004
#define QOSMGMT_DEBUG_DETAIL	0x0008
#define QOSMGMT_DEBUG_TRACE	0x0010
#define QOSMGMT_DEBUG_PRINT	0x0020
#define QOSMGMT_DEBUG_PRPKT	0x0040
#define QOSMGMT_DEBUG_SH_TRACE	0x0080
#define QOSMGMT_DEBUG_ASSERT	0x0100

#if !defined(QM_CLI_APP)
#define QM_LOG_FILE 1
#endif

#ifdef QM_LOG_FILE
extern const char *qm_log_file_name;
extern void qm_log_printf(const char *fmt, ...);
#define QM_LOG(fmt, arg...) do { \
	if (qm_log_file_name) \
		qm_log_printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
} while (0)
#else /* QM_LOG_FILE */
#define QM_LOG(fmt, arg...)
#endif /* !QM_LOG_FILE */

#define QOSMGMT_DEFAULT_LEVEL (QOSMGMT_DEBUG_PRINT | QOSMGMT_DEBUG_ERROR)

#define QOSMGMT_ERROR(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		qosmgmt_cons_append(__FUNCTION__, __LINE__, fmt, ##arg); \
		if (SYSLOG_ENAB) \
			syslog(LOG_ERR, "%s: "fmt,  __FUNCTION__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_ERROR) \
			printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define QOSMGMT_WARNING(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_WARNING) \
			printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define QOSMGMT_INFO(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		qosmgmt_cons_append(__FUNCTION__, __LINE__, fmt, ##arg); \
		if (SYSLOG_ENAB) \
			syslog(LOG_INFO, "%s: "fmt,  __FUNCTION__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_INFO) \
			printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define QOSMGMT_DEBUG(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_DETAIL) \
			printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define QOSMGMT_TRACE(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_TRACE) \
			printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define QOSMGMT_PRINT(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		qosmgmt_cons_append(__FUNCTION__, __LINE__, fmt, ##arg); \
		if (SYSLOG_ENAB) \
			syslog(LOG_ERR, "%s: "fmt,  __FUNCTION__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_PRINT) \
			printf("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } while (0)

#define QOSMGMT_MEMDBG(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		qosmgmt_cons_append(__FUNCTION__, __LINE__, fmt, ##arg); \
		if (SYSLOG_ENAB) \
			syslog(LOG_ERR, "%s: "fmt,  __FUNCTION__, ##arg); } while (0)

#define QOSMGMT_SH_TRACE(fmt, arg...) \
	do {	QM_LOG("QOSMGMT >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); \
		if (qosmgmt_debug_level & QOSMGMT_DEBUG_SH_TRACE) \
			printf("QOSMGMT-SH >>%s(%d): "fmt, __FUNCTION__, __LINE__, ##arg); } \
			while (0)

#define QOSMGMT_PRPKT(msg, buf, nbytes) \
	do { if (qosmgmt_debug_level & QOSMGMT_DEBUG_PRPKT) \
			prhex(msg, buf, nbytes); } while (0)

#define ASSERT(exp) do { \
		if (!(exp)) \
			qosmgmt_cons_append(__FUNCTION__, __LINE__, "assert(FALSE)\n"); \
		if ((qosmgmt_debug_level & QOSMGMT_DEBUG_ASSERT) && !(exp)) { \
			printf("QOSMGMT >>%s(%d): assert(FALSE)\n", __FUNCTION__, __LINE__); \
			assert(0); \
		} \
	} while (0)

#define QOSMGMT_VPRINT(fmt, arg) \
		do { if (qosmgmt_debug_level & QOSMGMT_DEBUG_PRINT) { \
			printf("QOSMGMT >> "); \
			vprintf(fmt, arg); } \
		} while (0)

#define QOSMGMT_IOVAR_ASSERT(ifname, iovar, ret) \
		do { \
			if ((ret) < 0) { \
				QOSMGMT_ERROR("%s : IOVAR (%s) FAILED. Error : %d\n", \
					(ifname), (iovar), (ret)); \
				assert(FALSE); \
				return ret; \
			} \
		} while (0)

#define SYSTEM_CALL(command) do { \
		int _sc_ret; \
		const char *_sc_cmd = (command); \
		QOSMGMT_INFO("Command: %s\n", _sc_cmd); \
		if ((_sc_ret = system(_sc_cmd))) { \
			if (_sc_ret == -1) \
				QOSMGMT_ERROR("ERROR: system call: %s [err: %s]\n", \
					_sc_cmd, strerror(errno)); \
			else \
				QOSMGMT_ERROR("ERROR: system call: %s " \
					"[exit: %d, signal: %d]\n", _sc_cmd, \
					WIFEXITED(_sc_ret) ? WEXITSTATUS(_sc_ret) : -1, \
					WIFSIGNALED(_sc_ret) ? WTERMSIG(_sc_ret) : -1); \
			raise(SIGSYS); \
		} \
	} while (0)

#define QMD_SYS_CMD(command) system(command)

#define COMMAND_VALID(command) qosmgmt_command_valid(command)

#define DIRECTORY_VALID(folder) qosmgmt_directory_valid(folder)

#define CHAR_FILE_VALID(file) qosmgmt_char_file_valid(file)

#define FC_FLUSH_MAC		"fc flush --mac "

#define QOSMGMT_BUFSIZE_1K	1024
#define QOSMGMT_BUFSIZE_4K	4096
#define QOSMGMT_BUFSIZE_8K	8192
#define QOSMGMT_IOCTL_MAXLEN    524288 /* 512KB to support large no. of STAs */

#define MAGIC_STRING "EOF"

#define QOSMGMT_OK	0
#define QOSMGMT_FAIL -1

#define QOSMGMT_DFLT_POLL_INTERVAL 1  /* default polling interval */

#define QOSMGMT_AF_TIMEOUT		5 /* sec */
#define QOSMGMT_AF_MAXRETRY		3

#define WL_QOSMGMT_MSCS_FEATURES (WL_QOSMGMT_MSCS | WL_QOSMGMT_ASR_AUTO_MSCS | WL_QOSMGMT_MSCS_AUTO)
#define WL_QOSMGMT_SCS_FEATURES (WL_QOSMGMT_SCS | WL_QOSMGMT_SCS_TRAFFIC_DESC)
#define WL_QOSMGMT_ASR_FEATURES (WL_QOSMGMT_ASR | WL_QOSMGMT_ASR_AUTO_MSCS)

#define QOSMAP_ENAB(enab) (enab & WL_QOSMGMT_QOSMAP)
#define MSCS_ENAB(enab) (enab & WL_QOSMGMT_MSCS)
#define SCS_ENAB(enab) (enab & WL_QOSMGMT_SCS)
#define DSCP_POLICY_ENAB(enab) (enab & WL_QOSMGMT_DSCP_POLICY)
#define ASR_ENAB(enab) (enab & WL_QOSMGMT_ASR)
#define ASR_AUTO_MSCS_ENAB(enab) (enab & WL_QOSMGMT_ASR_AUTO_MSCS)
#define DSCP_POLICY_AUTO_ENAB(enab) (enab & WL_QOSMGMT_DSCP_POLICY_AUTO)
#define LLAPI_ENAB(enab) (enab & WL_QOSMGMT_LLAPI)
#define MSCS_AUTO_ENAB(enab) (enab & WL_QOSMGMT_MSCS_AUTO)
#ifdef BCM_QOSMGMT_R3
#define SCS_TRAFFIC_DESC_ENAB(enab) (enab & WL_QOSMGMT_SCS_TRAFFIC_DESC)
#else
#define SCS_TRAFFIC_DESC_ENAB(enab) (FALSE)
#endif /* BCM_QOSMGMT_R3 */

#define REMOTE_IFNAME		"remote"

#define IS_MESH(mode)	I5_IS_MULTIAP_AGENT(mode)
#define IS_MESH_REPEATER(mode) (IS_MESH(mode) && !I5_IS_MULTIAP_CONTROLLER(mode))
#define IS_MESH_ROOT(mode) (IS_MESH(mode) && I5_IS_MULTIAP_CONTROLLER(mode))

#define NFT_CMD_LEN (SYS_CMD_LEN  + 128)

/* forward declaration */
struct sh_utils;

typedef enum {
	QOSMGMT_QOSMAP = 0,
	QOSMGMT_MSCS = 1,
	QOSMGMT_SCS = 2,
	QOSMGMT_DSCP_POLICY = 3,
	QOSMGMT_ALL = 4
} qosmgmt_type;

typedef enum {
	QOSMGMT_ENTRY_STABLE			= 0,
	QOSMGMT_ENTRY_ADD_IN_PROGRESS		= 1,
	QOSMGMT_ENTRY_DEL_IN_PROGRESS		= 2,
	QOSMGMT_ENTRY_REPLACE_IN_PROGRESS	= 3
} qosmgmt_entry_state_t;

static const char qosmgmt_type_str[QOSMGMT_ALL][12] = {
	"qosmap",
	"mscs",
	"scs",
	"dscp policy"
};

typedef enum {
	QOSMGMT_POLICY_ACCEPTED         = 0,
	QOSMGMT_POLICY_DECLINED         = 1,
	QOSMGMT_POLICY_CLASSIFIER_NOT_SUPPORTED  = 2,
	QOSMGMT_POLICY_INSUFFICIENT_RESOURCES = 3,
	QOSMGMT_POLICY_RESET         = 4,
	QOSMGMT_POLICY_ADD_IN_PROGRESS     = 5,
	QOSMGMT_POLICY_DEL_IN_PROGRESS     = 6,
	QOSMGMT_POLICY_LAST				= 7
} qosmgmt_policy_entry_state_t;

static const char policy_type_str[QOSMGMT_POLICY_LAST][30] = {
	"ACCEPTED",
	"DECLINED",
	"NOT_SUPPORTED",
	"INSUFFICIENT_RESOURCES",
	"RESET",
	"ADD_INP",
	"DEL_INP"
};

typedef struct qosmgmt qosmgmt_t;
typedef void (*qosmgmt_af_cb_t)(qosmgmt_t *qosmgmt, struct ether_addr stamac, bool success,
	bool try_del);

typedef struct actframe_entry {
	struct actframe_entry *next;
	qosmgmt_type type;
	char ifname[IFNAMSIZ];			/* interface */
	struct ether_addr stamac;		/* MAC addr */
	uint32 packetId;
	void *actframe_buf;			/* ioctl buffer */
	uint actframe_buflen;			/* ioctl buffer length */
	int retry;
	qosmgmt_af_cb_t cb_func;
} actframe_entry_t;

#define INVALID_IDX (0xFFu)

typedef struct qosmgmt_iface_info {
	char ifname[IFNAMSIZ];		/* map interface name */
	uint32 enable_flag;
	bool mlo_enable;
} qosmgmt_iface_info_t;

typedef struct qm_rsb_update {
	struct qm_rsb_update *next;
	int try_count;
	int time_stamp; /* Last time it was tried */
	app_event_wbd_client_path_changed_t updated_path;
} qm_rsb_update_t;

typedef struct qosmgmt {
	int timeout;			/* default 5 sec */
	int maxretry;			/* default 3 retry */
	int num_entries;		/* total number of entries */
	uint16 pktid;
	uint8 policy_dialog_token;
	actframe_entry_t *head;
	int eapd_fd;			/* to receive eapd events */
	int mesh_fd;			/* to receive HLE mesh messages */
	int mesh_ipc_fd;		/* to receive IPC mesh messages */
	int appevent_fd;		/* to receive APPEVENT messages */
	int cli_fd;			/* to receive cli message */
	bcm_usched_handle *usched_hdl;  /* Handle to Micro Scheduler Module */
	uint multiap_mode;
	char bh_ifname[WL_MAXRADIOS][IFNAMSIZ];
	bool flowring_exp;
	struct sh_utils *sh;
	qosmgmt_iface_info_t iface_info_list[WL_MAXRADIOS * WL_MAXBSSCFG];
	char if_list[IFNAMSIZ * WL_MAXRADIOS * WL_MAXBSSCFG]; /* list of all wlX.Y IF names */
	char *mscs_disallowed_list;
	char *scs_disallowed_list;
	qm_rsb_update_t *rsb_update;
	bool syslog_enab;
} qosmgmt_t;

#define QM_HASH_TABLE_SIZE 128

typedef struct qos_char {
	bool valid;
	uint32 ctrl_info;
	uint32 min_srv_interval;
	uint32 max_srv_interval;
	uint32 min_data_rate;
	uint32 delay_bound;
	bool applied;
} qos_char_t;

#define SCS_PARAM_STR_LEN	256
typedef struct tclas {
	int ver;
	int param_count;
	char param_str[SCS_PARAM_STR_LEN];
} tclas_t;

typedef struct ie {
	uint8 *descr_ie;
	uint32 descr_len;
} ie_t;

typedef struct qm_scs_entry {
	int			scsID;
	tclas_t			tclas;
	qos_char_t		qos_char;
	qosmgmt_entry_state_t	state;
	ie_t			scs_inp;
	ie_t			scs_cur;
	struct qm_scs_entry	*next;
} qm_scs_entry_t;

typedef struct qm_mscs_entry {
	uint8	up_bitmap; /* bitmap of zero means invalid entry */
	uint8	up_limit;
	uint32	stream_timeout;
	bool	external_request;
	ie_t	mscs_ie;
} qm_mscs_entry_t;

typedef struct qm_policy_entry {
	uint8 id;
	time_t timestamp;
	qosmgmt_policy_entry_state_t state; /* Accepted or rejected or pending */
	struct qm_policy_entry *next;
} qm_policy_entry_t;

typedef struct qm_lsa_params {
	struct ether_addr	ea;	/* sta mac */
	ll_api_dir_t		dir;	/* direction: DL */
	uint8			tid;	/* TID: 0 - 7 */
	uint32			min_servintrvl;	/* minimum service interval (msec) */
	uint32			max_servintrvl;	/* maximum service interval (msec) */
	uint32			mean_datarate;	/* mean datarate in kbps */
	ll_api_srcid_t		src_id;	/* Low Latency trigger source */
	bool			force; /* force on all mlo interfaces */
} qm_lsa_params_t;

typedef struct qm_llapi_entry {
	qm_lsa_params_t ll_params;
	struct qm_llapi_entry *next;
} qm_llapi_entry_t;

typedef struct qm_sta_entry {
	struct ether_addr ea;
	char ifname[IFNAMSIZ];
	uint32 sta_cap;
	qm_mscs_entry_t mscs_param; /* Only one MSCS command per sta */
	qm_scs_entry_t *scs_list;  /* There could be more than one SCS entry */
	int scs_count;
	int scs_count_tclas;
	int scs_count_qoschar;
	bool scs_tclas_add_inp;
	qm_policy_entry_t *policy_list;  /* There could be more than one SCS entry */
	int policy_count;
	qm_llapi_entry_t *llapi_list;
	int llapi_count;

	uint8 num_links; /* == 0 for Legacy, >= 1 for ML Links */
	struct ether_addr link_addr[MAX_MLO_LINKS];
	char link_ifname[MAX_MLO_LINKS][IFNAMSIZ];
} qm_sta_entry_t;
typedef qm_sta_entry_t*	qm_sta_entry_ptr_t;

typedef struct qm_sta_entry_ll {
	struct ether_addr ea;
	qm_sta_entry_t *sta_e;
	struct qm_sta_entry_ll *next;
} qm_sta_entry_ll_t;

typedef struct qm_sta_info_list {
	int mscs_sta_count;
	int asr_sta_count;
	int scs_sta_count;
	int scs_sta_count_tclas;
	int scs_global_count;
	int policy_sta_count;
	qm_sta_entry_ll_t *hash_table[QM_HASH_TABLE_SIZE];
} qm_sta_info_list_t;

typedef struct qm_mlo_info {
	uint8 num_links;
	char map_ifname[IFNAMSIZ];
	struct ether_addr mld_addr;
	struct ether_addr link_addr[MAX_MLO_LINKS];
	char link_ifname[MAX_MLO_LINKS][IFNAMSIZ];
} qm_mlo_info_t;

extern qosmgmt_t g_qosmgmt;
extern qm_sta_info_list_t qm_sta_list;
extern bool netfilter_mod_available;
extern bool netfilter_pre_loaded;
extern bool netfilter_active;

#define KERNEL_MODULE_LEN 64u
#define KERNEL_MODULE_V1 "br_netfilter"
#define KERNEL_MODULE_V2 "nf_conntrack_bridge"
extern char kernel_module[KERNEL_MODULE_LEN];

extern int scs_per_client_max;
extern int scs_global_max;
extern uint wfa_mode;

#ifdef SUPPORT_NF_TABLES
#define INVALID_NFT_RULE_HANDLE	-1
/* nft commands for br_netfilter.ko */
void nftables_deinit_v1();
void nftables_init_v1();

/* nft commands for nf_conntrack_bridge.ko */
void nftables_deinit_v2();
void nftables_init_v2();
#else
void iptables_deinit();
void iptables_init();
#endif /* SUPPORT_NF_TABLES */

bool qosmgmt_command_valid(char *cmd);

bool qosmgmt_directory_valid(char *folder);

bool qosmgmt_char_file_valid(char *file);

int qosmgmt_update_iface_cap(qosmgmt_t *qosmgmt, char *ifname);
qosmgmt_iface_info_t *qosmgmt_get_iface_info(qosmgmt_t *qosmgmt, char *ifname);

void qosmgmt_clear_state();
uint32 qosmgmt_get_iface_enable(qosmgmt_t *qosmgmt, char *ifname);
void qosmgmt_dump();
qm_sta_entry_ll_t *qosmgmt_get_sta_entry_ll(const uint8 *da, qm_sta_entry_ll_t **prev_ll);

qm_sta_entry_t *qosmgmt_get_sta_entry(const uint8 *da, char *ifname, bool create);

qm_sta_entry_ll_t *qosmgmt_free_sta_entry(const uint8 *da);

qm_sta_entry_ll_t *qosmgmt_del_sta_entry(qosmgmt_t *qosmgmt, const uint8 *da);

bool qosmgmt_get_iface_mlo_enab(qosmgmt_t *qosmgmt, char *ifname);
void qosmgmt_update_iflist(qosmgmt_t *qosmgmt);
int qosmgmt_get_mlo_map_ifname(qosmgmt_t *qosmgmt, char *ifname, char *map_ifname);

#endif /* _qm_main_h_ */
