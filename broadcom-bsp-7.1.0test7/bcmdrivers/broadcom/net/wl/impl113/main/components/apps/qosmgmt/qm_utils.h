/*
 * QoS Management - utils include file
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
 * $Id: qm_utils.h $
 */

#ifndef _qm_utils_h_
#define _qm_utils_h_

#include <wlutils.h>
#include <arpa/inet.h>
#include "qm_main.h"

typedef enum {
	IPTABLES_ADD = 0,
	IPTABLES_DEL = 1
} iptables_entry_type_t;

#define QM_HASH(da)	((da[0] ^ da[1] ^ da[2] ^ da[3] ^ da[4] ^ da[5]) % QM_HASH_TABLE_SIZE)
#define SYS_CMD_LEN	128

#define IPTABLES_STR	"tables -t mangle"
#define WDS_IF_PREFIX_LEN	3

#ifndef QM_CLI_APP
#define SYSLOG_ENAB (g_qosmgmt.syslog_enab)
void qosmgmt_cons_append(const char *func, int line, const char *fmt, ...);
void *qm_mallocz(size_t size, const char *func, int line);
void  qm_mfree(void *addr, const char *func, int line);
#define MALLOCZ(size)  qm_mallocz((size), (__FUNCTION__), (__LINE__))
#define MFREE(addr)    ({qm_mfree((addr), (__FUNCTION__), (__LINE__)); (addr) = NULL;})
#else
#define SYSLOG_ENAB 0
#define qosmgmt_cons_append(a, b, c, ...)
#define MALLOCZ(size)  calloc(1, (size))
#define MFREE(addr)    ({ free(addr); (addr) = NULL; })
#endif

/* Console logging functions - circular buffer for QOSMGMT_ERROR/QOSMGMT_INFO */
void qosmgmt_cons_init(qosmgmt_t *qosmgmt);

void qm_binit(struct bcmstrbuf *b, char *buf, uint size);
int qm_bprintf(struct bcmstrbuf *b, const char *fmt, ...);
void qm_bprhex(struct bcmstrbuf *b, const char *msg, const uint8 *buf, int len);
void qosmgmt_hexdump_ascii(const char *title, char *buf, int len);

actframe_entry_t * qosmgmt_add_actframe_entry(qosmgmt_t *qosmgmt,
  char *ifname, const uint8 *stamac, qosmgmt_type type);
int qosmgmt_delete_actframe_entry(qosmgmt_t *qosmgmt, char *ifname,
  char *stamac, qosmgmt_type type);

#ifdef NOT_USED
int qosmgmt_dump_actframe_list(qosmgmt_t *qosmgmt, char *ifname,
  qosmgmt_type type);
#endif /* NOT_USED */

int qosmgmt_send_actionframe_entry(qosmgmt_t *qosmgmt, actframe_entry_t *af_entry);

int qosmgmt_delete_actionframe_pktid(qosmgmt_t *qosmgmt, uint32 packetId);

void qosmgmt_actionframe_done(qosmgmt_t *qosmgmt, uint32 packetId, bool success);

void qosmgmt_actionframe_watchdog(qosmgmt_t *qosmgmt);

int qosmgmt_mscs_iptables_init();
void qosmgmt_iptables_clear();
void qosmgmt_get_iflist(char *buffer, int buflen);
void qosmgmt_sta_entries_dump(struct bcmstrbuf *strbuf);
uint32 qosmgmt_get_enable_flag(char *ifname);

int qosmgmt_update_vndr_cap_ie(qosmgmt_t *qosmgmt, char *ifname, bool add);

uint32 bzerocmp(void *s, size_t n);

#define INVALID_IE_ID 0xffffu
uint16 qm_get_ie_id(uint8 *ie, uint8 ie_len);

int qm_ll_iovar_cmd(char *ifname, const uint8 *sa, uint16 cmd_id,
	uint32 min_trig_interval, uint32 max_trig_interval, uint32 mean_datarate,
	ll_api_dir_t dir, uint8 tid, ll_api_srcid_t src_id);
#ifdef SUPPORT_NF_TABLES
int nft_get_handle(char *chain, char *param_str);
int nft_get_valid_handle(char *chain, char *param_str);
#endif /* SUPPORT_NF_TABLES */

void qosmgmt_reset_kernel_filter();
void qosmgmt_init_kernel_filter();

int qosmgmt_update_sta_cap(qosmgmt_t *qosmgmt, char *ifname, const uint8 *da, wl_qosmgmt_map_t map);

int qosmgmt_get_connected_ap_ifname(qosmgmt_t *qosmgmt, struct ether_addr *ea, char *ap_ifname);

#endif /* _qm_utils_h_ */
