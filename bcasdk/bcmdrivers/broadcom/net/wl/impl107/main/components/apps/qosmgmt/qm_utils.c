/*
 * QoS Management - utils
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
 * $Id: qm_utils.c $
 */

#include <bcmparams.h>
#include <bcmiov.h>
#include <stdarg.h>
#include <802.11.h>
#include <dscp_policy.h>
#include <signal.h>
#include <getopt.h>
#include <ethernet.h>
#include <bcmeth.h>
#include <bcmevent.h>
#include "qm_utils.h"
#include "qm_dscp.h"
#include "qm_scs.h"

#include <stdarg.h>
#include <time.h>
#include <syslog.h>

#define QOSMGMT_BASE_PKTID	0x514D0000u /* {'Q', 'M', NULL, NULL} */

#define PKTID_COUNTER_SHIFT	0u
#define PKTID_COUNTER_MASK	0xFFFu
#define PKTID_TYPES_SHIFT	12u

/*
 * Console log buffer - QOSMGMT_ERROR/QOSMGMT_INFO logging (qosmgmtd).
 */

#define QOSMGMT_CONSOLE_BUFSZ_16K  (16u * 1024u)
#define QOSMGMT_CONSOLE_BUFSZ_8K   (8u * 1024u)

static size_t console_bufsz = 0;
static char *console_buf = NULL;
static size_t console_pos;	/* Write position for circular buffer */
static uint32 console_inited;

void *
qm_mallocz(size_t size, const char *func, int line)
{
      void *pbuffer = NULL;
      pbuffer = calloc(1, size);

      QOSMGMT_MEMDBG("%s:%d ptr:%p size:%d\n", func, line, pbuffer, (int)(size));

      return pbuffer;
}

void
qm_mfree(void *addr, const char *func, int line)
{
	QOSMGMT_MEMDBG("%s:%d ptr:%p\n", func, line, addr);
	if (addr != NULL) {
		free(addr);
	}
}

/* Initialization of bcmstrbuf structure */
void
qm_binit(struct bcmstrbuf *b, char *buf, uint size)
{
	b->origsize = b->size = size;
	b->origbuf = b->buf = buf;
	if (size > 0) {
		buf[0] = '\0';
	}
}

/**
 * Buffer sprintf wrapper to guard against buffer overflow
 *
 * At function return, b->buf will not point at the NULL character, but instead one character
 * before that. Likewise, b->buflen does not take the NULL character into account.
 */
int
qm_bprintf(struct bcmstrbuf *b, const char *fmt, ...)
{
	va_list args;
	int r = 0;

	va_start(args, fmt);
	if (b == NULL) {
		QOSMGMT_VPRINT(fmt, args);
		goto end;
	}
	/* vsnprintf returns the number of characters written, *excluding* the NULL character */
	r = vsnprintf(b->buf, b->size, fmt, args);
	/* Non Ansi C99 compliant returns -1,
	 * Ansi compliant return r >= b->size,
	 * bcmstdlib returns 0, handle all
	 */
	/* r == 0 is also the case when strlen(fmt) is zero.
	 * typically the case when "" is passed as argument.
	 */
	if ((r == -1) || (r >= (int)b->size)) {
		b->size = 0;
	} else {
		b->size -= r;
		b->buf += r;
	}
end:
	va_end(args);
	return r;
}

void
qm_bprhex(struct bcmstrbuf *b, const char *msg, const uint8 *buf, int len)
{
	int i;
	if (msg != NULL && msg[0] != '\0') {
		qm_bprintf(b, "%s", msg);
	}

	for (i = 0; i < len; i ++) {
		qm_bprintf(b, "%02x", buf[i]);
	}

	qm_bprintf(b, "\n");
}

void
qosmgmt_hexdump_ascii(const char *title, char *buf, int len)
{
	int i;
	if (!(qosmgmt_debug_level & QOSMGMT_DEBUG_TRACE))
		return;

	printf("%s[%d]:", title, len);
	for (i = 0; i < len; i++) {
		if ((i&0xf) == 0)
			printf("\n%04x: ", i);
		printf("%02X ", buf[i]);
	}
	printf("\n\n");
}

/* generate unique packet id for actframe */
uint32
qosmgmt_pktid_get(qosmgmt_t *qosmgmt, qosmgmt_type type)
{
	uint32 packetId = QOSMGMT_BASE_PKTID;

	ASSERT(type <= QOSMGMT_DSCP_POLICY);

	qosmgmt->pktid++;
	qosmgmt->pktid &= PKTID_COUNTER_MASK;

	/* generate unique packet id */
	packetId |= type << PKTID_TYPES_SHIFT;
	packetId |= qosmgmt->pktid << PKTID_COUNTER_SHIFT;

	return packetId;
}

actframe_entry_t *
qosmgmt_add_actframe_entry(qosmgmt_t *qosmgmt, char *ifname, const uint8 *stamac, qosmgmt_type type)
{
	actframe_entry_t *entry = NULL;
	char macstr[32];
	uint actframe_buflen;

	entry = MALLOCZ(sizeof(actframe_entry_t));
	if (entry == NULL) {
		goto fail;
	}

	actframe_buflen = strlen("actframe") + 1 + sizeof(wl_af_params_t);
	entry->actframe_buf = MALLOCZ(actframe_buflen);
	if (entry->actframe_buf == NULL) {
		goto fail;
	}
	entry->actframe_buflen = actframe_buflen;

	eacopy(stamac, entry->stamac.octet);
	strlcpy(entry->ifname, ifname, sizeof(entry->ifname));
	entry->type = type;
	entry->packetId = htod32(qosmgmt_pktid_get(qosmgmt, type));

	entry->next = qosmgmt->head;
	qosmgmt->head = entry;

	qosmgmt->num_entries++;

	QOSMGMT_INFO("[ADD] : ifname:%s MAC=%s type:%d pktid:%04x\n",
		entry->ifname, ether_etoa(entry->stamac.octet, macstr),
		entry->type, entry->packetId);

	return entry;

fail:
	if (entry) {
		MFREE(entry);
	}
	return NULL;
}

int
qosmgmt_delete_actframe_entry(qosmgmt_t *qosmgmt, char *ifname, char *stamac, qosmgmt_type type)
{
	actframe_entry_t *entry = NULL;
	actframe_entry_t *prev = NULL;
	char macstr[32];
	int ret = BCME_OK;

	entry = qosmgmt->head;
	while (entry) {
		if ((entry->type == type) &&
			(strncmp(entry->ifname, ifname, IFNAMSIZ) == 0) &&
			(memcmp((char *)&entry->stamac, stamac, ETHER_ADDR_LEN) == 0)) {
			break;
		}
		prev = entry;
		entry = entry->next;
	}

	if (entry == NULL) {
		/* can't find the entry */
		ret = BCME_NOTFOUND;
		ASSERT(0);
	} else if (prev == NULL) {
		/* found the entry at head */
		qosmgmt->head = entry->next;
	} else {
		/* found entry at middle */
		prev->next = entry->next;
	}

	/* delete the entry */
	if (entry) {
		QOSMGMT_INFO("[DEL] : ifname:%s MAC=%s type:%d pktid:%04x retry:%d\n",
			entry->ifname, ether_etoa(entry->stamac.octet, macstr),
			entry->type, entry->packetId, entry->retry);

		if (entry->actframe_buf) {
			MFREE(entry->actframe_buf);
		}
		MFREE(entry);
		qosmgmt->num_entries--;
	}
	if (qosmgmt->num_entries < 0) {
		QOSMGMT_ERROR("Negative pending actframe count %d\n",
			qosmgmt->num_entries);
		ASSERT(0);
	}

	return ret;
}

int
qosmgmt_dump_actframe_list(qosmgmt_t *qosmgmt, char *ifname, qosmgmt_type type)
{
	actframe_entry_t *entry = NULL;
	char macstr[ETHER_ADDR_STR_LEN];
	int idx = 0;

	QOSMGMT_INFO("[DUMP] : num entries:%d ifname:%s type:%d\n",
		qosmgmt->num_entries, ifname, type);

	entry = qosmgmt->head;
	while (entry) {
		if (((ifname == NULL) ||
			(strncmp(ifname, entry->ifname, IFNAMSIZ) == 0)) &&
			((entry->type == type) || (type == QOSMGMT_ALL))) {
			QOSMGMT_INFO(" [%03d] : ifname:%s MAC=%s packetId:%04x type:%d retry:%d\n",
				idx++, entry->ifname, ether_etoa(entry->stamac.octet, macstr),
				entry->packetId, entry->type, entry->retry);
		}
		entry = entry->next;
	}

	return BCME_OK;
}

int
qosmgmt_send_actionframe_entry(qosmgmt_t *qosmgmt, actframe_entry_t *entry)
{
	int ret = BCME_OK;
	char macstr[ETHER_ADDR_STR_LEN];

	ASSERT(entry->actframe_buf != NULL);
	ASSERT(entry->actframe_buflen != 0);

	ret = wl_ioctl(entry->ifname, WLC_SET_VAR, entry->actframe_buf, entry->actframe_buflen);
	if (ret < 0) {
		QOSMGMT_ERROR("Error: Failed to send %s action frame, ifname=%s, MAC=%s\n",
			(entry->type < QOSMGMT_ALL) ? qosmgmt_type_str[entry->type] : "unknown",
			entry->ifname,
			ether_etoa(entry->stamac.octet, macstr));
	} else {
		QOSMGMT_INFO("Success: %s action frame scheduled, ifname=%s, MAC=%s\n",
			(entry->type < QOSMGMT_ALL) ? qosmgmt_type_str[entry->type] : "unknown",
			entry->ifname,
			ether_etoa(entry->stamac.octet, macstr));
	}

	return ret;
}

void
qosmgmt_get_iflist(char *buffer, int buflen)
{
	int i, j;
	char ifname[IFNAMSIZ], vir_ifname[IFNAMSIZ+6];
	int l = 0;

	bzero(buffer, buflen);

	/* for loop for all interfaces */
	for (i = 0; i < WL_MAXRADIOS; i++) {
		sprintf(ifname, "wl%d", i);

		if (!wl_probe(ifname)) {
			l += snprintf(buffer + l, buflen - l, " %s", ifname);

			/* for loop for all virtual BSS interface */
			for (j = 1; j < WL_MAXBSSCFG; j++) {
				sprintf(vir_ifname, "%s.%d", ifname, j);
				if (!wl_probe(vir_ifname)) {
					l += snprintf(buffer + l, buflen - l, " %s", vir_ifname);
				}
			}
		}
	}
}

int
qosmgmt_delete_actionframe_pktid(qosmgmt_t *qosmgmt, uint32 packetId)
{
	actframe_entry_t *entry = NULL;

	entry = qosmgmt->head;
	while (entry) {
		if (entry->packetId == packetId) {
			/* delete this entry */
			qosmgmt_delete_actframe_entry(qosmgmt, entry->ifname,
				(char *)&entry->stamac, entry->type);
			break;
		}
		entry = entry->next;
	}

	return BCME_OK;
}

static void
qosmgmt_scs_sta_entries_dump(qm_sta_entry_t *sta_e, struct bcmstrbuf *strbuf)
{
	qm_scs_entry_t *scs_e = sta_e->scs_list;

	qm_bprintf(strbuf, "  SCS entries count: %d "
		"(tclas: %d, qoschar: %d)\n", sta_e->scs_count,
		sta_e->scs_count_tclas, sta_e->scs_count_qoschar);

	while (scs_e) {
		qm_bprintf(strbuf, "    scsID: %d, state: %d\n",
			scs_e->scsID, scs_e->state);

		if (TCLAS_VALID(scs_e->tclas)) {
			qm_bprintf(strbuf, "     ver: %d param_count: %d\n",
				scs_e->tclas.ver, scs_e->tclas.param_count);
			qm_bprintf(strbuf, "     cmd:%s\n",
				scs_e->tclas.param_str);
		}

		if (QOS_CHAR_VALID(scs_e->qos_char)) {
			qm_bprintf(strbuf, "     Qos char: ctrl:0x%x (tid:%d, dir:%s), "
				"min:%u, max:%u, rate:%u, delay:%u, applied:%s\n",
				scs_e->qos_char.ctrl_info,
				QOS_CHAR_TID(scs_e->qos_char),
				(QOS_CHAR_DIR(scs_e->qos_char) ==
					DOT11_QOS_CHAR_DIR_UL) ? "UL" : "DL",
				scs_e->qos_char.min_srv_interval,
				scs_e->qos_char.max_srv_interval,
				scs_e->qos_char.min_data_rate,
				scs_e->qos_char.delay_bound,
				scs_e->qos_char.applied ? "True" : "False");
		}

		if (scs_e->scs_inp.descr_ie) {
			qm_bprhex(strbuf, "     inp_descr: ",
				scs_e->scs_inp.descr_ie,
				scs_e->scs_inp.descr_len);
		}

		if (scs_e->scs_cur.descr_ie) {
			qm_bprhex(strbuf, "     descr: ",
				scs_e->scs_cur.descr_ie,
				scs_e->scs_cur.descr_len);
		}

		scs_e = scs_e->next;
	}
}

void
qosmgmt_sta_entries_dump(struct bcmstrbuf *strbuf)
{
	int i;
	qm_sta_entry_ll_t *sta_ll;
	qm_sta_entry_ll_t *temp_ll;
	qm_sta_entry_t *sta_e;
	int mscs_sta_count = 0;
	int scs_sta_count = 0;
	int total_sta_count = 0;
	char macstr[ETHER_ADDR_STR_LEN];
	char mld_macstr[ETHER_ADDR_STR_LEN];
	int idx;

	qm_bprintf(strbuf, "QoS Management stations entries\n");
	qm_bprintf(strbuf, "Station counts => MSCS: %d SCS: %d (tclas: %d) (global scs req: %d), "
		"Policy: %d, ASR: %d\n",
		qm_sta_list.mscs_sta_count, qm_sta_list.scs_sta_count,
		qm_sta_list.scs_sta_count_tclas, qm_sta_list.scs_global_count,
		qm_sta_list.policy_sta_count, qm_sta_list.asr_sta_count);

	for (i = 0; i < QM_HASH_TABLE_SIZE; i++) {
		sta_ll = qm_sta_list.hash_table[i];
		while (sta_ll != NULL) {
			sta_e = sta_ll->sta_e;
			total_sta_count++;

			/* skip if (link != mld) */
			if (eacmp(sta_ll->ea.octet, sta_e->ea.octet)) {
				sta_ll = sta_ll->next;
				continue;
			}

			for (idx = 0; idx < sta_e->num_links; idx++) {
				temp_ll = qosmgmt_get_sta_entry_ll(sta_e->link_addr[idx].octet,
					NULL);
				qm_bprintf(strbuf, "MLO LINK: %s/MLD-%s\n",
					ether_etoa(temp_ll->ea.octet, macstr),
					ether_etoa(sta_e->ea.octet, mld_macstr));
			}

			qm_bprintf(strbuf, "STA: %s ifname:%s cap: ( %s%s%s%s%s%s%s%s%s)\n",
				ether_etoa(sta_e->ea.octet, macstr), sta_e->ifname,
				QOSMAP_ENAB(sta_e->sta_cap) ? "QOSMAP ":"",
				MSCS_ENAB(sta_e->sta_cap) ? "MSCS ":"",
				SCS_ENAB(sta_e->sta_cap) ? "SCS ":"",
				DSCP_POLICY_ENAB(sta_e->sta_cap) ? "POLICY ":"",
				ASR_ENAB(sta_e->sta_cap) ? "ASR ":"",
				ASR_AUTO_MSCS_ENAB(sta_e->sta_cap) ? "ASR_AUTO_MSCS ":"",
				LLAPI_ENAB(sta_e->sta_cap) ? "LLAPI ":"",
				MSCS_AUTO_ENAB(sta_e->sta_cap) ? "MSCS_AUTO ":"",
				SCS_TRAFFIC_DESC_ENAB(sta_e->sta_cap) ? "SCS_TRAFFIC_DESC ":"");
			if (MSCS_ENAB(sta_e->sta_cap)) {
				qm_mscs_entry_t *mscs = &sta_e->mscs_param;
				mscs_sta_count++;
				qm_bprintf(strbuf, "MSCS up_bitmap: 0x%x, up_limit: %d, "
					"timeout: %d\n", mscs->up_bitmap, mscs->up_limit,
					mscs->stream_timeout);
				if (mscs->mscs_ie.descr_ie) {
					qm_bprhex(strbuf, "  MSCS descr: ",
						mscs->mscs_ie.descr_ie, mscs->mscs_ie.descr_len);
				}
			}

			if (SCS_ENAB(sta_e->sta_cap)) {
				scs_sta_count++;
				qosmgmt_scs_sta_entries_dump(sta_e, strbuf);
			}

			sta_ll = sta_ll->next;
		}
	}

	qm_bprintf(strbuf, "Total STA list count: %d\n", total_sta_count);

	if ((qm_sta_list.mscs_sta_count != mscs_sta_count) ||
		(qm_sta_list.scs_sta_count != scs_sta_count)) {
		qm_bprintf(strbuf, "ERROR: Station list is corrupted (%d:%d, %d:%d)\n",
			qm_sta_list.mscs_sta_count, mscs_sta_count,
			qm_sta_list.scs_sta_count, scs_sta_count);
		ASSERT(0);
	}
}

uint32
qosmgmt_get_enable_flag(char *ifname)
{
	uint16 type, len;
	uint16 cmd_len;
	char ioctl_buf[WLC_IOCTL_SMLEN];
	bcm_iov_buf_t *iov_buf = NULL;
	bcm_iov_buf_t *resp_buf = NULL;
	const bcm_xtlv_t *pxtlv;
	const uint8 *data;
	int ret;
	uint32 enable = 0;

	bzero(ioctl_buf, sizeof(ioctl_buf));
	strncpy(ioctl_buf, "qosmgmt", sizeof(ioctl_buf));
	cmd_len = strlen(ioctl_buf) + 1;
	iov_buf = (bcm_iov_buf_t *)(ioctl_buf + cmd_len);
	iov_buf->version = WL_QOSMGMT_IOV_VERSION;
	iov_buf->id = WL_QOSMGMT_CMD_ENABLE;
	if ((ret = wl_ioctl(ifname, WLC_GET_VAR, ioctl_buf, WLC_IOCTL_SMLEN)) < 0) {
		QOSMGMT_ERROR("Error: Failed to get QosMgmt enable flag, ifname=%s, ret=%d\n",
			ifname, ret);
		return 0;
	}

	resp_buf = (bcm_iov_buf_t *)ioctl_buf;
	pxtlv = (const bcm_xtlv_t *)resp_buf->data;
	bcm_xtlv_unpack_xtlv(pxtlv, &type, &len, &data, BCM_XTLV_OPTION_ALIGN32);
	if (len < sizeof(enable)) {
		QOSMGMT_ERROR("Error: Failed to get QosMgmt enable flag, ifname=%s\n", ifname);
		return 0;
	}

	enable = htod32(*(uint32 *)data);

	QOSMGMT_TRACE("type:%x, len:%x, enable:0x%x\n", type, len, enable);

	return enable;
}

void
qosmgmt_actionframe_done(qosmgmt_t *qosmgmt, uint32 packetId, bool success)
{
	actframe_entry_t *entry, *prev = NULL;
	char macstr[ETHER_ADDR_STR_LEN];

	if ((packetId & QOSMGMT_BASE_PKTID) != QOSMGMT_BASE_PKTID) {
		QOSMGMT_TRACE("Non qosmgmt action frame. Ignoring packet ID: 0x%x\n", packetId);
		return;
	}

	/* find the entry */
	entry = qosmgmt->head;
	while (entry) {
		if (entry->packetId == packetId) {
			break;
		}
		prev = entry;
		entry = entry->next;
	}
	if (!entry) {
		QOSMGMT_ERROR("No entry for action with packet ID: 0x%x\n", packetId);
		return;
	}

	ether_etoa(entry->stamac.octet, macstr);
	if (!success && entry->retry < qosmgmt->maxretry) {
		/* Failed and retry */
		entry->retry++;
		QOSMGMT_INFO("[RETRY] : ifname:%s MAC=%s type:%d pktid:%04x"
			" retry:%d\n", entry->ifname,
			ether_etoa(entry->stamac.octet, macstr),
			entry->type, entry->packetId, entry->retry);

		qosmgmt_send_actionframe_entry(qosmgmt, entry);
	} else {

		/* Succeeded OR failed and max retry count reached */
		if (entry->cb_func) {
			entry->cb_func(qosmgmt, entry->stamac, success, TRUE);
		}
		/* delete this entry */
		if (!prev) {
			qosmgmt->head = entry->next;
		} else {
			prev->next = entry->next;
		}
		QOSMGMT_INFO("[DEL] : ifname:%s MAC=%s type:%d pktid:%04x retry:%d\n",
			entry->ifname, ether_etoa(entry->stamac.octet, macstr),
			entry->type, entry->packetId, entry->retry);

		if (entry->actframe_buf != NULL) {
			MFREE(entry->actframe_buf);
		}
		MFREE(entry);
		qosmgmt->num_entries--;
		if (qosmgmt->num_entries < 0) {
			QOSMGMT_ERROR("Negative pending actframe count %d\n",
			qosmgmt->num_entries);
			ASSERT(0);
		}
	}
}

int
qosmgmt_update_vndr_cap_ie(qosmgmt_t *qosmgmt, char *ifname, bool add)
{
	vndr_ie_setbuf_t *ie_setbuf;
	char ioctl_buf[WLC_IOCTL_SMLEN];
	uint32 flag = VNDR_IE_BEACON_FLAG | VNDR_IE_PRBRSP_FLAG;
	int used_len, iecount;
	vndr_ie_info_t *ieinfo;
	wfa_cap_ie_t *wfa_cap_ie;
	uint16 tot_cap_len = WFA_CAP_IE_HDR_SIZE + WFA_CAP_IE_DATA_LEN; /* WFA Capabilities IE */
	uint8 cap_bits = 0;
	int ret = BCME_OK;
	qosmgmt_iface_info_t *iface_info;
	uint avail_len = sizeof(ioctl_buf);

	iface_info = qosmgmt_get_iface_info(qosmgmt, ifname);
	if (iface_info == NULL) {
		QOSMGMT_ERROR("Invalid interface info \"%s\"\n", ifname);
		return BCME_BADARG;
	}

	if (!DSCP_POLICY_ENAB(iface_info->enable_flag) &&
		!SCS_TRAFFIC_DESC_ENAB(iface_info->enable_flag)) {
		QOSMGMT_INFO("WFA Capabilities not enabled on interface \"%s\" (flag:0x%x)\n",
			ifname, iface_info->enable_flag);
		return BCME_OK;
	}

	bzero(ioctl_buf, sizeof(ioctl_buf));

	if (avail_len < ((uint)strlen("vndr_ie") + 1)) {
		QOSMGMT_ERROR("No space in buffer\n");
		return BCME_BUFTOOSHORT;
	}
	strncpy(ioctl_buf, "vndr_ie", sizeof(ioctl_buf));
	ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';
	used_len = strlen(ioctl_buf) + 1;
	avail_len -= strlen(ioctl_buf) + 1;

	if (avail_len < sizeof(*ie_setbuf)) {
		QOSMGMT_ERROR("No space in buffer\n");
		return BCME_BUFTOOSHORT;
	}
	ie_setbuf = (vndr_ie_setbuf_t *)(ioctl_buf + used_len);
	avail_len -= sizeof(*ie_setbuf);
	if (add) {
		strncpy(ie_setbuf->cmd, "add", VNDR_IE_CMD_LEN);
	} else {
		strncpy(ie_setbuf->cmd, "del", VNDR_IE_CMD_LEN);
	}

	/* Buffer contains only 1 IE */
	iecount = htod32(1);
	memcpy((void *)&ie_setbuf->vndr_ie_buffer.iecount, &iecount, sizeof(int));

	ieinfo = (vndr_ie_info_t *)&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0];
	ieinfo->pktflag = flag;

	if (avail_len < (sizeof(*wfa_cap_ie) -
			sizeof(ieinfo->vndr_ie_data)) + sizeof(cap_bits)) {
		QOSMGMT_ERROR("No space in buffer\n");
		return BCME_BUFTOOSHORT;
	}
	wfa_cap_ie = (wfa_cap_ie_t *)&ie_setbuf->vndr_ie_buffer.vndr_ie_list[0].vndr_ie_data;
	wfa_cap_ie->id = DOT11_MNG_VS_ID; /* 0xDD */
	wfa_cap_ie->len = tot_cap_len - TLV_HDR_LEN;

	wfa_cap_ie->capabilities_len = WFA_CAP_IE_DATA_LEN; /* WFA Capabilities length */

	/* Copy WFA OUI */
	memcpy(wfa_cap_ie->oui, WFA_OUI, WFA_OUI_LEN);

	/* WFA capablities OUI type */
	wfa_cap_ie->oui_type = WFA_CAP_VSIE_OUI_TYPE;

	/* advertize the DSCP capability */
	if (DSCP_POLICY_ENAB(iface_info->enable_flag)) {
		cap_bits |= QOS_MGMT_CAP_DSCP_POLICY;
		if (DSCP_POLICY_AUTO_ENAB(iface_info->enable_flag)) {
			cap_bits |= QOS_MGMT_CAP_UNSOLICIT_DSCP_POLICY_AT_ASSOC;
		}
	}
#ifdef BCM_QOSMGMT_R3
	if (SCS_TRAFFIC_DESC_ENAB(iface_info->enable_flag)) {
		cap_bits |= QOS_MGMT_CAP_SCS_TRAFFIC_DESCRIPTION;
	}
#endif /* BCM_QOSMGMT_R3 */
	memcpy(wfa_cap_ie->capabilities, &cap_bits, sizeof(cap_bits));

	ret = wl_ioctl(ifname, WLC_SET_VAR, ioctl_buf, WLC_IOCTL_SMLEN);
	if (ret < 0) {
		QOSMGMT_ERROR("Error: Failed to add DSCP policy IE for interface: %s\n", ifname);
	} else {
		QOSMGMT_INFO("Success: %s DSCP policy IE for interface: %s\n",
			add ? "Added": "Deleted", ifname);
	}

	return ret;
}

uint32
bzerocmp(void *s, size_t n)
{
	uint8 *p = (uint8 *)s;
	size_t i;

	for (i = 0; i < n; i++) {
		if (p[i] != 0) {
			/* return non-zero if any byte is non-zero */
			return 1;
		}
	}

	/* return 0 if all bytes are zero */
	return 0;
}

/* get id or ext id */
uint16
qm_get_ie_id(uint8 *ie, uint8 ie_len)
{
	if (ie_len < TLV_HDR_LEN) {
		return INVALID_IE_ID;
	}
	if (ie[TLV_TAG_OFF] != DOT11_MNG_ID_EXT_ID) {
		return ie[TLV_TAG_OFF];
	}

	if ((ie_len < TLV_EXT_HDR_LEN) || (ie[TLV_LEN_OFF] == 0)) {
		return INVALID_IE_ID;
	}
	return ie[TLV_TAG_OFF] + ie[TLV_BODY_OFF];
}

int
qm_ll_iovar_cmd(char *ifname, const uint8 *sa, uint16 cmd_id, uint32 min_trig_interval,
	uint32 max_trig_interval, uint32 mean_datarate, ll_api_dir_t dir, uint8 tid,
	ll_api_srcid_t src_id)
{
	uint16 buflen, buflen_start, cmd_len;
	bcm_iov_buf_t *iov_buf = NULL;
	uint8 *pxtlv = NULL;
	int ret = BCME_OK;
	char ioctl_buf[WLC_IOCTL_MEDLEN];
	uint16 ioctl_buflen;

	bzero(ioctl_buf, sizeof(ioctl_buf));
	strncpy(ioctl_buf, "lsa", sizeof(ioctl_buf));
	ioctl_buf[sizeof(ioctl_buf) - 1] = '\0';
	cmd_len = strlen(ioctl_buf) + 1;
	iov_buf = (bcm_iov_buf_t *)(ioctl_buf + cmd_len);

	iov_buf->version = WL_LSA_IOV_VERSION;
	iov_buf->id = cmd_id;
	pxtlv = (uint8 *)&iov_buf->data[0];

	buflen = buflen_start = WLC_IOCTL_MEDLEN - cmd_len - sizeof(bcm_iov_buf_t);
	ioctl_buflen = cmd_len + sizeof(bcm_iov_buf_t);

	/* STA MAC Address */
	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_STA_MAC,
		ETHER_ADDR_LEN, sa, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_DIR,
			sizeof(dir), (const uint8 *)&dir, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen, WL_LSA_XTLV_TID,
		sizeof(tid), (const uint8 *)&tid, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
		WL_LSA_XTLV_SRCID, sizeof(src_id),
		(const uint8 *)&src_id, BCM_XTLV_OPTION_ALIGN32);
	if (ret != BCME_OK) {
		goto fail;
	}

	if (cmd_id == WL_LSA_CMD_LSA_ADD)
	{
		if (min_trig_interval != 0) {
			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
				WL_LSA_XTLV_MIN_SERVINTRVL, sizeof(min_trig_interval),
				(const uint8 *)&min_trig_interval, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}

		if (max_trig_interval != 0) {
			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
				WL_LSA_XTLV_MAX_SERVINTRVL, sizeof(max_trig_interval),
				(const uint8 *)&max_trig_interval, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}

		if (mean_datarate != 0) {
			ret = bcm_pack_xtlv_entry(&pxtlv, &buflen,
				WL_LSA_XTLV_MEAN_DATARATE, sizeof(mean_datarate),
				(const uint8 *)&mean_datarate, BCM_XTLV_OPTION_ALIGN32);
			if (ret != BCME_OK) {
				goto fail;
			}
		}
	}

	iov_buf->len = buflen_start - buflen;
	ioctl_buflen += buflen_start - buflen;

	ret = wl_ioctl(ifname, WLC_SET_VAR, ioctl_buf, ioctl_buflen);

fail:
	return ret;
}

/*
 * Console logging buffer - QOSMGMT_ERROR / QOSMGMT_INFO logging (qosmgmtd).
 * Simple circular buffer implementation for in-memory log retention.
 * Used by daemon for debug tracing;
 *
 * Design:
 * - 128KB circular char buffer with write position that wraps on overflow
 * - Timestamp format: HHMMSS.mmm generated inline using clock_gettime()
 * - Log format: "QOSMGMT: HHMMSS.mmm: function: message"
 * - Oldest logs overwritten as buffer wraps, preserving most recent activity
 * - Signal-safe: skips logging if called from signal handler to prevent corruption
 */

static int
console_buf_alloc(void)
{
	size_t sizes[] = {
		QOSMGMT_CONSOLE_BUFSZ_16K,
		QOSMGMT_CONSOLE_BUFSZ_8K
	};
	int i;

	for (i = 0; i < ARRAYSIZE(sizes); i++) {
		console_buf = (char *)MALLOCZ(sizes[i]);
		if (console_buf != NULL) {
			console_bufsz = sizes[i];
			return BCME_OK;  /* Success */
		}
	}
	/* All allocations failed */
	console_buf = NULL;
	console_bufsz = 0;
	return BCME_NOMEM;  /* Failure */
}

/* Initialize circular console buffer */
void
qosmgmt_cons_init(void)
{
	if (console_inited) {
		return;
	}

	if (console_buf_alloc()) {
		QOSMGMT_ERROR("Failed to allocate console buffer\n");
		return;
	}
	console_pos = 0;
	console_inited = 1u;
}

/* Append timestamped log entry to circular buffer */
void
qosmgmt_cons_append(const char *func, int line, const char *fmt, ...)
{
	va_list ap;
	char line_buf[256]; /* Temporary buffer for complete formatted entry */
	int n;
	struct timespec ts;
	struct tm tmb;
	char ts_buf[16]; /* Timestamp buffer: "HHMMSS.mmm\0" = 12 bytes */
	int ms;
	size_t i, len;

	if (!console_buf || !console_inited) {
		return;
	}

	/* Generate timestamp inline using CLOCK_REALTIME */
	if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
		(void)snprintf(ts_buf, sizeof(ts_buf), "?");
	} else if (localtime_r(&ts.tv_sec, &tmb) == NULL) {
		(void)snprintf(ts_buf, sizeof(ts_buf), "?");
	} else {
		/* Wall time as HHMMSS.mmm (e.g. 003441.702) */
		ms = (int)(ts.tv_nsec / 1000000L);
		(void)snprintf(ts_buf, sizeof(ts_buf), "%02d%02d%02d.%03d",
			tmb.tm_hour, tmb.tm_min, tmb.tm_sec, ms);
	}

	/* Format the prefix: "QOSMGMT: HHMMSS.mmm: function: " */
	n = snprintf(line_buf, sizeof(line_buf), "QOSMGMT>> %s: %s(%d): ",
		ts_buf, func != NULL ? func : "?", line);
	if (n < 0 || n >= (int)sizeof(line_buf)) {
		return;
	}

	/* Append formatted message to temp buffer after prefix */
	va_start(ap, fmt);
	n = vsnprintf(line_buf + n, sizeof(line_buf) - n, fmt, ap);
	va_end(ap);
	if (n < 0) {
		return;
	}

	len = strlen(line_buf);

	/* Write complete entry to circular buffer, char-by-char with wraparound */
	for (i = 0; i < len; i++) {
		console_buf[console_pos] = line_buf[i];
		console_pos = (console_pos + 1) % console_bufsz;
	}
}

#ifdef SUPPORT_NF_TABLES
static int
nft_get_handle_v1(int ver, char *chain, char *cmd_postfix)
{
	FILE *fp;
	int handle = -1;
	char cmd_prefix[SYS_CMD_LEN];
	char command[NFT_CMD_LEN];

	snprintf(cmd_prefix, SYS_CMD_LEN, "nft -a list chain ip%s ip%s_mangle %s",
		(ver == 4) ? "" : "6", (ver == 4) ? "" : "6", chain);

	snprintf(command, NFT_CMD_LEN, "%s | grep -i \"%s\" 2>/dev/null", cmd_prefix, cmd_postfix);

	fp = popen(command, "r");
	if (fp == NULL) {
		QOSMGMT_ERROR("Unable to execute cmd:%s\n", command);
		goto done;
	}

	if (fscanf(fp, "%*[^#]# handle %d", &handle) == EOF) {
		QOSMGMT_ERROR("Can't get NFT handle for chain %s, postfix %s\n",
			chain, cmd_postfix);
		pclose(fp);
		goto done;
	}
	pclose(fp);

	QOSMGMT_TRACE("command:%s\n", command);
	QOSMGMT_TRACE("ver: 0x%x, handle:%d\n", ver, handle);

done:
	return handle;
}

static int
nft_get_handle_v2(int ver, char *chain, char *cmd_postfix)
{
	FILE *fp;
	int handle = -1;
	char cmd_prefix[SYS_CMD_LEN];
	char command[NFT_CMD_LEN];

	snprintf(cmd_prefix, SYS_CMD_LEN, "nft -a list chain bridge br_filter %s", chain);

	snprintf(command, NFT_CMD_LEN, "%s | grep -i -E \"%s\" 2>/dev/null",
		cmd_prefix, cmd_postfix);

	fp = popen(command, "r");
	if (fp == NULL) {
		QOSMGMT_ERROR("Unable to execute cmd:%s\n", command);
		goto done;
	}

	if (fscanf(fp, "%*[^#]# handle %d", &handle) == EOF) {
		QOSMGMT_ERROR("Can't get NFT handle for chain %s, postfix %s\n",
			chain, cmd_postfix);
		pclose(fp);
		goto done;
	}
	pclose(fp);

	QOSMGMT_TRACE("command:%s, handle:%d\n", command, handle);

done:
	return handle;
}

int
nft_get_handle(int ver, char *chain, char *cmd_postfix)
{
	int handle = -1;

	if (!strncmp(kernel_module, KERNEL_MODULE_V2, strlen(KERNEL_MODULE_V2))) {
		handle = nft_get_handle_v2(ver, chain, cmd_postfix);
	} else if (!strncmp(kernel_module, KERNEL_MODULE_V1, strlen(KERNEL_MODULE_V1))) {
		handle = nft_get_handle_v1(ver, chain, cmd_postfix);
	}

	return handle;
}
#endif /* SUPPORT_NF_TABLES */

void
qosmgmt_reset_kernel_filter()
{
	char command[SYS_CMD_LEN];

	BCM_REFERENCE(command);

	QOSMGMT_INFO("netfilter module avail: %d, active: %d\n",
		netfilter_mod_available, netfilter_active);
	QOSMGMT_INFO("scs_sta_count_tclas: %d mscs_sta_count: %d\n",
		qm_sta_list.scs_sta_count_tclas, qm_sta_list.mscs_sta_count);

	if (netfilter_active && qm_sta_list.scs_sta_count_tclas == 0 &&
			qm_sta_list.mscs_sta_count == 0) {
#ifdef SUPPORT_NF_TABLES
		if (!strncmp(kernel_module, KERNEL_MODULE_V2,
			strlen(KERNEL_MODULE_V2))) {
			nftables_deinit_v2();
		} else if (!strncmp(kernel_module, KERNEL_MODULE_V1,
			strlen(KERNEL_MODULE_V1))) {
			nftables_deinit_v1();
		}
#else
		iptables_deinit();
#endif /* SUPPORT_NF_TABLES */
		if (netfilter_mod_available) {
			/* Remove kernel_module */
			snprintf(command, SYS_CMD_LEN, "rmmod %s &> /dev/null", kernel_module);
			SYSTEM_CALL(command);
		}

		netfilter_active = FALSE;
	}
}

void
qosmgmt_init_kernel_filter()
{
	char command[SYS_CMD_LEN];

	QOSMGMT_INFO("netfilter_active: %d, scs_sta_count_tclas: %d mscs_sta_count: %d\n",
		netfilter_active, qm_sta_list.scs_sta_count_tclas, qm_sta_list.mscs_sta_count);

	if (!netfilter_active) {
		if (netfilter_mod_available) {
			snprintf(command, SYS_CMD_LEN, "modprobe %s &> /dev/null", kernel_module);
			SYSTEM_CALL(command);
		}
#ifdef SUPPORT_NF_TABLES
		if (!strncmp(kernel_module, KERNEL_MODULE_V2,
			strlen(KERNEL_MODULE_V2))) {
			nftables_init_v2();
		} else if (!strncmp(kernel_module, KERNEL_MODULE_V1,
			strlen(KERNEL_MODULE_V1))) {
			nftables_init_v1();
		}
#else
		iptables_init();
#endif /* SUPPORT_NF_TABLES */

		netfilter_active = TRUE;
	}
}
