/*
 * DHD debugability support
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Dual:>>
 *
 * $Id: dhd_debug.c 880521 2026-10-13 22:32:38Z $
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <dngl_stats.h>
#include <dhd.h>
#include <dhd_dbg.h>
#include <linux_dbg.h>
#include <dhd_debug.h>
#include <dhd_bus.h>
#include <event_log.h>
#include <event_trace.h>
#include <msgtrace.h>

#ifdef DHD_EFI
#if !defined(offsetof)
#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)
#endif	/* !defined(offsetof) */
#define container_of(ptr, type, member) \
		(type *)((char *)(ptr) - offsetof(type, member))
#endif /* DHD_EFI */

struct map_table {
	uint16 fw_id;
	uint16 host_id;
	char *desc;
};

typedef union {
	uint32 val;
	char * addr;
} u_dbg_arg;

struct map_table event_map[] = {
	{WLC_E_AUTH, WIFI_EVENT_AUTH_COMPLETE, "AUTH_COMPLETE"},
	{WLC_E_ASSOC, WIFI_EVENT_ASSOC_COMPLETE, "ASSOC_COMPLETE"},
	{TRACE_FW_AUTH_STARTED, WIFI_EVENT_FW_AUTH_STARTED, "AUTH STARTED"},
	{TRACE_FW_ASSOC_STARTED, WIFI_EVENT_FW_ASSOC_STARTED, "ASSOC STARTED"},
	{TRACE_FW_RE_ASSOC_STARTED, WIFI_EVENT_FW_RE_ASSOC_STARTED, "REASSOC STARTED"},
	{WLC_E_DISASSOC, WIFI_EVENT_DISASSOCIATION_REQUESTED, "DIASSOC REQUESTED"},
	{WLC_E_REASSOC, WIFI_EVENT_RE_ASSOCIATION_REQUESTED, "REASSOC REQUESTED"},
	{TRACE_ROAM_SCAN_STARTED, WIFI_EVENT_ROAM_REQUESTED, "ROAM REQUESTED"},
	{WLC_E_BEACON_FRAME_RX, WIFI_EVENT_BEACON_RECEIVED, "BEACON Received"},
	{TRACE_ROAM_SCAN_STARTED, WIFI_EVENT_ROAM_SCAN_STARTED, "ROAM SCAN STARTED"},
	{TRACE_ROAM_SCAN_COMPLETE, WIFI_EVENT_ROAM_SCAN_COMPLETE, "ROAM SCAN COMPLETED"},
	{TRACE_ROAM_AUTH_STARTED, WIFI_EVENT_ROAM_AUTH_STARTED, "ROAM AUTH STARTED"},
	{WLC_E_AUTH, WIFI_EVENT_ROAM_AUTH_COMPLETE, "ROAM AUTH COMPLETED"},
	{TRACE_FW_RE_ASSOC_STARTED, WIFI_EVENT_ROAM_ASSOC_STARTED, "ROAM ASSOC STARTED"},
	{WLC_E_ASSOC, WIFI_EVENT_ROAM_ASSOC_COMPLETE, "ROAM ASSOC COMPLETED"},
	{TRACE_ROAM_SCAN_COMPLETE, WIFI_EVENT_ROAM_SCAN_COMPLETE, "ROAM SCAN COMPLETED"},
	{TRACE_BT_COEX_BT_SCO_START, WIFI_EVENT_BT_COEX_BT_SCO_START, "BT SCO START"},
	{TRACE_BT_COEX_BT_SCO_STOP, WIFI_EVENT_BT_COEX_BT_SCO_STOP, "BT SCO STOP"},
	{TRACE_BT_COEX_BT_SCAN_START, WIFI_EVENT_BT_COEX_BT_SCAN_START, "BT COEX SCAN START"},
	{TRACE_BT_COEX_BT_SCAN_STOP, WIFI_EVENT_BT_COEX_BT_SCAN_STOP, "BT COEX SCAN STOP"},
	{TRACE_BT_COEX_BT_HID_START, WIFI_EVENT_BT_COEX_BT_HID_START, "BT HID START"},
	{TRACE_BT_COEX_BT_HID_STOP, WIFI_EVENT_BT_COEX_BT_HID_STOP, "BT HID STOP"},
	{WLC_E_EAPOL_MSG, WIFI_EVENT_FW_EAPOL_FRAME_RECEIVED, "FW EAPOL PKT RECEIVED"},
	{TRACE_FW_EAPOL_FRAME_TRANSMIT_START, WIFI_EVENT_FW_EAPOL_FRAME_TRANSMIT_START,
	"FW EAPOL PKT TRANSMITED"},
	{TRACE_FW_EAPOL_FRAME_TRANSMIT_STOP, WIFI_EVENT_FW_EAPOL_FRAME_TRANSMIT_STOP,
	"FW EAPOL PKT TX STOPPED"},
	{TRACE_BLOCK_ACK_NEGOTIATION_COMPLETE, WIFI_EVENT_BLOCK_ACK_NEGOTIATION_COMPLETE,
	"BLOCK ACK NEGO COMPLETED"},
#ifdef WDS_FREXP
	{WLC_E_WDS_RS_ASSOC, WIFI_EVENT_ASSOC_COMPLETE, "WDS_ASSOC_COMPLETE"},
#endif /* WDS_FREXP */
};

typedef struct dhddbg_loglist_item {
	dll_t list;
	prcd_event_log_hdr_t prcd_log_hdr;
} loglist_item_t;

static int
dhd_dbg_msgtrace_seqchk(uint32 *prev, uint32 cur)
{
	/* normal case including wrap around */
	if ((cur == 0 && *prev == 0xFFFFFFFF) || ((cur - *prev) == 1)) {
		goto done;
	} else if (cur == *prev) {
		DHD_EVENT(("%s duplicate trace\n", __FUNCTION__));
		return -1;
	} else if (cur > *prev) {
		DHD_EVENT(("%s lost %d packets\n", __FUNCTION__, cur - *prev));
	} else {
		DHD_EVENT(("%s seq out of order, dhd %d, dongle %d\n",
			__FUNCTION__, *prev, cur));
	}
done:
	*prev = cur;
	return 0;
}

static void
dhd_dbg_msgtrace_msg_parser(void *event_data, uint32 datalen)
{
	msgtrace_hdr_t *hdr;
	char *data, *s;
	static uint32 seqnum_prev = 0;

	if (!event_data) {
		DHD_ERROR(("%s: event_data is NULL\n", __FUNCTION__));
		return;
	}

	hdr = (msgtrace_hdr_t *)event_data;
	data = (char *)event_data + MSGTRACE_HDRLEN;

	/* Verify msgtrace hdr len against the event datalen to avoid OOB write */
	if (datalen < MSGTRACE_HDRLEN ||
	    ntoh16(hdr->len) > (datalen - MSGTRACE_HDRLEN)) {
		DHD_ERROR(("%s: invalid msgtrace len %u, datalen %u\n",
			__FUNCTION__, ntoh16(hdr->len), datalen));
		return;
	}
	/* There are 2 bytes available at the end of data */
	data[ntoh16(hdr->len)] = '\0';

	if (ntoh32(hdr->discarded_bytes) || ntoh32(hdr->discarded_printf)) {
		DHD_DBGIF(("WLC_E_TRACE: [Discarded traces in dongle -->"
			"discarded_bytes %d discarded_printf %d]\n",
			ntoh32(hdr->discarded_bytes),
			ntoh32(hdr->discarded_printf)));
	}

	if (dhd_dbg_msgtrace_seqchk(&seqnum_prev, ntoh32(hdr->seqnum)))
		return;

	/* Display the trace buffer. Advance from
	 * \n to \n to avoid display big
	 * printf (issue with Linux printk )
	 */
	while (*data != '\0' && (s = strstr(data, "\n")) != NULL) {
		*s = '\0';
		DHD_FWLOG(("[FWLOG] %s\n", data));
		data = s+1;
	}
	if (*data)
		DHD_FWLOG(("[FWLOG] %s", data));
}

#ifdef SHOW_LOGTRACE
#define DATA_UNIT_FOR_LOG_CNT 4

#if defined(STRICT_GCC_WARNINGS) && defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

static int
replace_percent_p_to_x(char *fmt)
{
	int p_to_x_done = FALSE;

	while (*fmt != '\0')
	{
		/* Skip characters will we see a % */
		if (*fmt++ != '%')
		{
			continue;
		}

		/*
		 * Skip any flags, field width and precision:
		 *Flags: Followed by %
		 * #, 0, -, ' ', +
		 */
		if (*fmt == '#')
			fmt++;

		if (*fmt == '0' || *fmt == '-' || *fmt == '+')
			fmt++;

		/*
		 * Field width:
		 * An optional decimal digit string (with non-zero first digit)
		 * specifying a minimum field width
		 */
		while (*fmt && bcm_isdigit(*fmt))
			fmt++;

		/*
		 * Precision:
		 * An optional precision, in the form of a period ('.')  followed by an
		 * optional decimal digit string.
		 */
		if (*fmt == '.')
		{
			fmt++;
			while (*fmt && bcm_isdigit(*fmt)) fmt++;
		}

		/* If %p is seen, change it to %x */
		if (*fmt == 'p')
		{
			*fmt = 'x';
			p_to_x_done = TRUE;
		}
		if (*fmt)
			fmt++;
	}

	return p_to_x_done;
}

/* buffer size for taf info + unit info + timestamp + fmt string from read-only data section */
#define FMTSTR_SIZE		384u
/* buffer size for FMTSTR_SIZE + string value of %s specifier from read-only data */
#define ROMSTR_SIZE		512u

#define LOG_PRINT_CNT_MAX	16u
#define EL_MSEC_PER_SEC	1000u
#define NANOSEC_IN_1_SECOND	1000000000u
#define EL_USEC_PER_MSEC	1000u
#ifdef DHD_LOG_PRINT_RATE_LIMIT
#define MAX_LOG_PRINT_COUNT 100u
#define LOG_PRINT_THRESH (1u * USEC_PER_SEC)
#endif
#define EL_PARSE_VER	"V02"

#ifdef SHOW_LOGTRACE

static bool
dhd_dbg_process_event_log_hdr(event_log_hdr_t *log_hdr, prcd_event_log_hdr_t *prcd_log_hdr)
{
	event_log_extended_hdr_t *ext_log_hdr = NULL;
	uint16 event_log_fmt_num;
	uint8 event_log_hdr_type;
	uint8 extended_fmtnum = 0;

	/* Identify the type of event tag, payload type etc..  */
	event_log_hdr_type = log_hdr->fmt_num & DHD_EVENT_LOG_HDR_MASK;
	event_log_fmt_num = (log_hdr->fmt_num >> DHD_EVENT_LOG_FMT_NUM_OFFSET) &
		DHD_EVENT_LOG_FMT_NUM_MASK;

	switch (event_log_hdr_type) {
		case DHD_OW_NB_EVENT_LOG_HDR:
			prcd_log_hdr->ext_event_log_hdr = FALSE;
			prcd_log_hdr->binary_payload = FALSE;
			break;
		case DHD_TW_NB_EVENT_LOG_HDR:
			prcd_log_hdr->ext_event_log_hdr = TRUE;
			prcd_log_hdr->binary_payload = FALSE;
			break;
		case DHD_BI_EVENT_LOG_HDR:
			if (event_log_fmt_num == DHD_OW_BI_EVENT_FMT_NUM) {
				prcd_log_hdr->ext_event_log_hdr = FALSE;
				prcd_log_hdr->binary_payload = TRUE;
			} else if (event_log_fmt_num == DHD_TW_BI_EVENT_FMT_NUM) {
				prcd_log_hdr->ext_event_log_hdr = TRUE;
				prcd_log_hdr->binary_payload = TRUE;
			} else {
				DHD_ERROR(("%s: invalid format number 0x%X\n",
					__FUNCTION__, event_log_fmt_num));
				return FALSE;
			}
			break;
		case DHD_INVALID_EVENT_LOG_HDR:
		default:
			DHD_ERROR(("%s: invalid event log header type 0x%X\n",
				__FUNCTION__, event_log_hdr_type));
			return FALSE;
	}

	/* Parse extended and legacy event log headers and populate prcd_event_log_hdr_t */
	if (prcd_log_hdr->ext_event_log_hdr) {
		ext_log_hdr = (event_log_extended_hdr_t *)
			((uint8 *)log_hdr - sizeof(event_log_hdr_t));
		extended_fmtnum = (ext_log_hdr->extended_fmtnum & DHD_EXT_FMTNUM_MASK);
	}
	/* Parse extended event log tag */
	if ((prcd_log_hdr->ext_event_log_hdr) && (ext_log_hdr != NULL)) {
		prcd_log_hdr->tag = ((ext_log_hdr->extended_tag &
			DHD_TW_VALID_TAG_BITS_MASK) << DHD_TW_EVENT_LOG_TAG_OFFSET) | log_hdr->tag;
	} else {
		prcd_log_hdr->tag = log_hdr->tag;
	}
	/* Parse extended format number */
	if ((event_log_hdr_type == DHD_TW_NB_EVENT_LOG_HDR) && (extended_fmtnum != 0)) {
		prcd_log_hdr->fmt_num_raw = (extended_fmtnum << 16) | log_hdr->fmt_num;
		prcd_log_hdr->fmt_num = (extended_fmtnum << 14) | event_log_fmt_num;

	} else {
		prcd_log_hdr->fmt_num_raw = log_hdr->fmt_num;
		prcd_log_hdr->fmt_num = event_log_fmt_num;
	}
	prcd_log_hdr->count = log_hdr->count;

	/* update arm cycle */
	/*
	 * For loegacy event tag :-
	 * |payload........|Timestamp| Tag
	 *
	 * For extended event tag:-
	 * |payload........|Timestamp|extended Tag| Tag.
	 *
	 */
	prcd_log_hdr->armcycle = prcd_log_hdr->ext_event_log_hdr ?
		*(uint32 *)(log_hdr - EVENT_TAG_TIMESTAMP_EXT_OFFSET) :
		*(uint32 *)(log_hdr - EVENT_TAG_TIMESTAMP_OFFSET);

	/* update event log data pointer address */
	prcd_log_hdr->log_ptr =
		(uint32 *)log_hdr - log_hdr->count - prcd_log_hdr->ext_event_log_hdr;

	/* handle error cases above this */
	return TRUE;
}

static void
dhd_log_enhanced_timestamp(eldbg_cmn_t *dbg, event_log_hdr_t *ts_hdr, uint32 *data)
{
	ets_msg_t *ets_msg_ptr = (ets_msg_t *)ts_hdr - ts_hdr->count;

	if (!dbg->event_log_ts_ver) {
		dbg->event_log_ts_ver = ets_msg_ptr->version;
	}

	switch (ets_msg_ptr->version) {
		case ENHANCED_TS_MSG_VERSION_1: {
			ets_msg_v1_t *ets = (ets_msg_v1_t *)ets_msg_ptr;
			if ((uint32*)ets >= data &&
				ts_hdr->count >= (sizeof(ets_msg_v1_t) / sizeof(uint32))) {
				DHD_MSGTRACE_LOG(("EVENT_LOG_ENHANCED_TS_V1: "
					"SYS:%08x CPU:%08x CPUFREQ:%u\n",
					ets->timestamp, ets->cyclecount, ets->cpu_freq));
			}
			break;
		}
		case ENHANCED_TS_MSG_VERSION_2: {
			ets_msg_v2_t *ets = (ets_msg_v2_t *)ets_msg_ptr->data;
			uint16 ets_msg_size = (ts_hdr->count - 1) * sizeof(uint32);
			if ((uint32*)ets >= data &&
				ts_hdr->count >= (sizeof(ets_msg_v2_t) / sizeof(uint32))) {
				if (memcpy_s(dbg->ets_msg, sizeof(dbg->ets_msg),
					ets_msg_ptr, ets_msg_size) != BCME_OK) {
					DHD_ERROR(("%s: memcpy_s failure\n", __FUNCTION__));
					break;
				}
				DHD_MSGTRACE_LOG(("EVENT_LOG_ENHANCED_TS_V2: "
					"SYS:%llu PTM:%llu HostTime:%llu\n",
					ets->sysuptime_ns, ets->ets_write_ptm_time,
					ets->host_time_offset));
			}
		}
		break;
		default:
			DHD_MSGTRACE_LOG(("%s unsupported timestamp version: %u\n",
				__FUNCTION__, ets_msg_ptr->version));
		break;
	}

}

static uint32
dhd_dbg_verboselog_handler(eldbg_cmn_t *dbg, prcd_event_log_hdr_t *plog_hdr,
	uint32 logset, uint32* data, char *buf_to_write, uint32 buflen)
{
	event_log_hdr_t *ts_hdr;
	uint32 *log_ptr = plog_hdr->log_ptr;
	uint32 *ts_data;
	uint32 parsed_len = 0;

	if (log_ptr < data) {
		DHD_ERROR(("Invalid log pointer, logptr : %p data : %p\n", log_ptr, data));
		return 0;
	}

	if (log_ptr > data) {
		/* Get time stamp if it's updated */
		ts_hdr = (event_log_hdr_t *)((char *)log_ptr - sizeof(event_log_hdr_t));
		if (ts_hdr->tag == EVENT_LOG_TAG_TS) {
			ts_data = (uint32 *)ts_hdr - ts_hdr->count;
			if (ts_data >= data) {
				DHD_MSGTRACE_LOG(("EVENT_LOG_TS[0x%08x]: SYS:%08x CPU:%08x\n",
					ts_data[ts_hdr->count - 1], ts_data[0], ts_data[1]));
			}
		} else if (ts_hdr->tag == EVENT_LOG_TAG_ENHANCED_TS) {
			dhd_log_enhanced_timestamp(dbg, ts_hdr, data);
		}
	}

	if (plog_hdr->tag == EVENT_LOG_TAG_MSCHPROFILE ||
		plog_hdr->tag == EVENT_LOG_TAG_MSCHPROFILE_TLV) {
		return 0;
	}

	/* print the message out in a logprint  */
	parsed_len = dhd_dbg_verboselog_printf(dbg, plog_hdr, log_ptr, logset,
		buf_to_write, buflen);
	return parsed_len;
}

#ifdef EVENT_LOG_TS

#define DIV_AND_MOD_U64_BY_U32(dividend, divisor)	do_div(dividend, divisor)

	/* (u32)remainder = (u64)dividend % (u32)divisor */
#define MOD_U64_BY_U32(dividend, divisor) ({					\
		uint64 temp_dividend = (dividend);				\
		uint32 rem = DIV_AND_MOD_U64_BY_U32(temp_dividend, (divisor));	\
		rem;								\
	})
#define BCMUTILS_EVENT_LOG_TS_CPU_FREQUENCY_MULTIPLE 1000u

/* Adapted from version 1 timestamp computation in logprint.c:process_event_log_data() */
static uint64
bcmutils_event_log_compute_current_time_v1(ets_msg_t *ets_msg, uint32 log_record_time)
{
	uint32 base_cycles;
	uint32 cpu_freq;
	uint64 base_time;
	int64 cycle_count_offset;

	ets_msg_v1_t *ets_msg_v1 = (ets_msg_v1_t *)ets_msg;

	/* ets_msg_v1->cyclecount is the ARM cycle count */
	base_cycles = ets_msg_v1->cyclecount;
	cpu_freq = ets_msg_v1->cpu_freq * BCMUTILS_EVENT_LOG_TS_CPU_FREQUENCY_MULTIPLE;

	/* ets_msg_v1->timestamp is in ms and holds sys up time */
	base_time = ets_msg_v1->timestamp;

	cycle_count_offset = log_record_time - base_cycles;
	if (cycle_count_offset >= 0) {
		base_time += (log_record_time - base_cycles)/cpu_freq;
	} else {
		/* Negative cycle_count_offset == counter wrapped */
		base_time += (log_record_time +
				(0xffffffffu - base_cycles))/cpu_freq;
	}

	/* basetime is in ms. convert to uint64 and return */
	return base_time;
}

static uint64
bcmutils_event_log_compute_current_time_v2(ets_msg_t *ets_msg, uint64 q4_log_record_time)
{
	ets_msg_v2_t *ets_msg_v2 = (ets_msg_v2_t *)ets_msg->data;
	uint64 ets_msg_40bit_ptm_time = ets_msg_v2->ets_write_ptm_time & 0xFFFFFFFFFFULL;
	uint64 el_40bit_log_record_time = q4_log_record_time << 8;

	uint64 delta_time;

	/* Corner case. The top 40 bits match indicating logging happened in the same time unit
	 * as recorded RAW PTM time in the ETS message.
	 */
	if (q4_log_record_time == (ets_msg_40bit_ptm_time >> 8)) {
		delta_time = 0;
	} else {
		delta_time = (el_40bit_log_record_time - ets_msg_40bit_ptm_time) &
			0xFFFFFFFFFFULL;
	}
	return ets_msg_v2->sysuptime_ns + delta_time;
}

static int
bcmutils_event_log_compute_current_time_1(void *ets_msg, uint64 log_record_time,
	uint64 *current_time)
{
	ets_msg_t *ets_msg_ptr = (ets_msg_t *)ets_msg;

	if (ets_msg_ptr == NULL) {
		return BCME_ERROR;
	}

	if (ets_msg_ptr->version == ENHANCED_TS_MSG_VERSION_1) {
		/* log record time is a 32-bit ARM cycle count */
		*current_time = bcmutils_event_log_compute_current_time_v1(ets_msg_ptr,
			(uint32) log_record_time);
	} else if (ets_msg_ptr->version == ENHANCED_TS_MSG_VERSION_2) {
		*current_time = bcmutils_event_log_compute_current_time_v2(ets_msg_ptr,
			log_record_time);
	} else {
		return BCME_VERSION;
	}

	return BCME_OK;
}

static void
dhd_dbg_fw_time(eldbg_cmn_t *dbg, uint32 arm_time_cycle, char *buf, uint32 len)
{
	uint64 ptm_fw_time_ns = 0;
	uint ret;
	struct bcmstrbuf b;
	struct bcmstrbuf *strbuf = &b;

	if (!buf) {
		DHD_ERROR(("%s NULL buf\n", __FUNCTION__));
		return;
	}

	bcm_binit(strbuf, buf, len);
	switch (dbg->event_log_ts_ver) {
		case ENHANCED_TS_MSG_VERSION_2:
			ret = bcmutils_event_log_compute_current_time_1(
				dbg->ets_msg, arm_time_cycle, &ptm_fw_time_ns);
			if (ret == BCME_OK) {
				bcm_bprintf(strbuf, "%lld.%lld",
					(do_div(ptm_fw_time_ns, NANOSEC_IN_1_SECOND)),
					(MOD_U64_BY_U32(ptm_fw_time_ns, NANOSEC_IN_1_SECOND)));
			} else {
				DHD_ERROR(("%s ret: %d ENHANCED_TS_MSG_VERSION_2 compute error\n",
					__FUNCTION__, ret));
			}
			break;
		case ENHANCED_TS_MSG_VERSION_1:
			bcm_bprintf(strbuf, "%06d.%03d",
				(arm_time_cycle / EL_MSEC_PER_SEC),
				(arm_time_cycle % EL_MSEC_PER_SEC));
			break;
		default:
			DHD_MSGTRACE_LOG(("%s unsupported timestamp version: %u\n",
				__FUNCTION__, dbg->event_log_ts_ver));
		break;
	}
}

#else

static void
dhd_dbg_fw_time(eldbg_cmn_t *dbg, time_us_t sysuptime_us, char *buf, uint32 len)
{
	ASSERT(buf != NULL);

	snprintf(buf, len, "%06d.%03d",
		(sysuptime_us / EL_USEC_PER_MSEC),
		(sysuptime_us % EL_USEC_PER_MSEC));
}

#endif /* EVENT_LOG_TS */

static void
dhd_dbg_parsing_percent_s(el_raw_info_t *el_raw_info, uint32 total_count,
	uint32 *log_ptr, char *fmtstr_loc_buf, u_dbg_arg *arg)
{
	char *str_buf[MAX_NO_OF_ARG];
	char *c_ptr = fmtstr_loc_buf;
	uint32 count, addr_val, raw_pos;
	bool is_found;
	uint32 copy_len;

	for (count = 0; count < (total_count - 1); count++) {

		is_found = FALSE;

		/* assign pointer from str_buf which is allocated in dhd_init_static_strs_array() */
		str_buf[count] = el_raw_info->str_buf + (count * SIZE_LOC_STR);
		/* search %s specifier in fmt and copy str data of rodata to local str buf */
		while (*c_ptr != '\0') {
			/* find % */
			if (*c_ptr++ != '%') {
				continue;
			}

			/* Skip modifiers (#, 0, -, +, ' ') followed by % */
			if ((*c_ptr == '#') || (*c_ptr == '0') || (*c_ptr == '-') ||
				(*c_ptr == '+') || (*c_ptr == ' ')) {
				c_ptr++;
			}

			/* Skip width with decimal digit string */
			while (*c_ptr && bcm_isdigit(*c_ptr)) {
				c_ptr++;
			}

			/* Skip a period ('.') followed by an decimal digit string */
			if (*c_ptr == '.') {
				c_ptr++;
				while (*c_ptr && bcm_isdigit(*c_ptr)) {
					c_ptr++;
				}
			}

			if (*c_ptr == 's') {
				/* found %s specifier */
				is_found = TRUE;
			}

			c_ptr++;
			break;
		}

		if (is_found) {
			/* check whether address is in read-only data section
			 * if the addr is in rodata, copy the string of rodata to the Nth str buf
			 * 1. check read-only data section first
			 * 2. if not, check pageable read-only string data section
			 * 3. if addr is not in all rodata range,  print addr value with (str)
			 */
			addr_val = log_ptr[count];
			if ((el_raw_info->raw_rodata) &&
				(addr_val > el_raw_info->rodata_start) &&
				(addr_val < el_raw_info->rodata_end)) {
				/* copy string in read-only data by addr value of %s */
				raw_pos = addr_val - el_raw_info->rodata_start;
				/* Use memcpy_s + null-termination to prevent
				 * an unbounded source scan.
				 */
				copy_len = MIN((uint32)(SIZE_LOC_STR - 1),
						el_raw_info->rodata_end - addr_val);
				(void)memcpy_s(str_buf[count], SIZE_LOC_STR,
						el_raw_info->raw_rodata + raw_pos, copy_len);
				str_buf[count][copy_len] = '\0';
			} else if (el_raw_info->raw_rodatastr &&
				(addr_val > el_raw_info->rodatastr_start) &&
				(addr_val < el_raw_info->rodatastr_end)) {
				/* copy string in pageable_rodatastr by addr value of %s */
				raw_pos = addr_val -
					el_raw_info->rodatastr_start;
				copy_len = MIN((uint32)(SIZE_LOC_STR - 1),
						el_raw_info->rodatastr_end - addr_val);
				(void)memcpy_s(str_buf[count], SIZE_LOC_STR,
						el_raw_info->raw_rodatastr + raw_pos, copy_len);
				str_buf[count][copy_len] = '\0';
			} else {
				/* if addr is not in read-only data,
				 * add "(str)" to indicate usecase of %s specifier
				 * and print address value
				 */
				snprintf(str_buf[count], SIZE_LOC_STR,
					"(str)0x%x", log_ptr[count]);
			}
			/* update addr value of union arg to indicate string */
			arg[count].addr = str_buf[count];
		} else {
			/* just copy the same value to data if it is not %s specifier */
			arg[count].val = log_ptr[count];
		}
	}
}

static uint32
dhd_dbg_parsing_string_printf(eldbg_cmn_t *dbg, prcd_event_log_hdr_t *plog_hdr,
	uint32 *log_ptr, char *buf_to_write, uint32 buflen)
{
	el_raw_info_t *el_raw_info = &dbg->el_raw_info;
	char fmtstr_loc_buf[ROMSTR_SIZE] = { 0 };
	char *fmted_buf;
	u_dbg_arg arg[MAX_NO_OF_ARG] = {{ 0 }};
	char ptm_fw_time[PTM_FW_TIME_LEN] = { 0 };
	int parsed_len = 0;
	if ((el_raw_info == NULL) || (plog_hdr == NULL)) {
		DHD_ERROR(("%s: el_raw_info or plog_hdr is NULL\n", __FUNCTION__));
		return parsed_len;
	}

	if ((plog_hdr->fmt_num) >= el_raw_info->num_fmts) {
		DHD_ERROR(("%s: fmt number: 0x%x out of range\n",
			__FUNCTION__, plog_hdr->fmt_num));
		return parsed_len;
	}

	if (plog_hdr->count > MAX_NO_OF_ARG) {
		DHD_ERROR(("%s: plog_hdr->count(%d) out of range\n",
			__FUNCTION__, plog_hdr->count));
		return parsed_len;
	}

	if (el_raw_info->str_buf == NULL) {
		DHD_ERROR(("%s: el_raw_info->str_buf is not allocated\n", __FUNCTION__));
		return parsed_len;
	}

	if (el_raw_info->fmted_buf == NULL) {
		DHD_ERROR(("%s: el_raw_info->fmted_buf is not allocated\n", __FUNCTION__));
		return parsed_len;
	}
	fmted_buf = el_raw_info->fmted_buf;

	/* clear str buf to get string data of %s specifier in rodata */
	bzero(el_raw_info->str_buf, (MAX_NO_OF_ARG * SIZE_LOC_STR));

	if (plog_hdr->tag == EVENT_LOG_TAG_MSCHPROFILE) {
		snprintf(fmtstr_loc_buf, FMTSTR_SIZE, "EL[%d][wl%d] %s",
			plog_hdr->tag, dbg->unit,
			el_raw_info->fmts[plog_hdr->fmt_num]);
		plog_hdr->count++;
	} else {
		dhd_dbg_fw_time(dbg, log_ptr[plog_hdr->count - 1],
			ptm_fw_time, sizeof(ptm_fw_time));
		snprintf(fmtstr_loc_buf, FMTSTR_SIZE, "EL[%d][wl%d] %s %s",
			plog_hdr->tag, dbg->unit,
			&ptm_fw_time[0],
			el_raw_info->fmts[plog_hdr->fmt_num]);
	}

	/* print the format string which will be needed for debugging incorrect formats */
	DHD_INFO(("%s: fmtstr_loc_buf = %s\n", __FUNCTION__, fmtstr_loc_buf));

	/* Replace all %p to %x to handle 32 bit %p */
	replace_percent_p_to_x(fmtstr_loc_buf);

	/* fill arg value of string value of %s specifier from read-only data */
	dhd_dbg_parsing_percent_s(el_raw_info, plog_hdr->count, log_ptr, fmtstr_loc_buf, arg);

	parsed_len = snprintf(fmted_buf, el_raw_info->fmted_buf_size, fmtstr_loc_buf,
		arg[0], arg[1], arg[2], arg[3], arg[4], arg[5], arg[6], arg[7],
		arg[8], arg[9], arg[10], arg[11], arg[12], arg[13], arg[14], arg[15],
		arg[16], arg[17], arg[18], arg[19], arg[20], arg[21], arg[22], arg[23],
		arg[24], arg[25], arg[26], arg[27], arg[28], arg[29], arg[30], arg[31],
		arg[32], arg[33], arg[34], arg[35], arg[36], arg[37], arg[38], arg[39],
		arg[40], arg[41], arg[42], arg[43], arg[44], arg[45], arg[46], arg[47],
		arg[48], arg[49], arg[50], arg[51], arg[52], arg[53], arg[54], arg[55],
		arg[56], arg[57], arg[58], arg[59]);

	if (buf_to_write != NULL) {
		/* copy a parsed log to the buf. len validataion in memcyp_s()
		 * it will be sent up to user space after pasring all logs of event log block
		 */
		if (memcpy_s(buf_to_write, buflen, fmted_buf, parsed_len) != BCME_OK) {
			parsed_len = 0;
			DHD_ERROR(("%s: failed to copy parsed logs to buf len %d, pared len %d\n",
				__FUNCTION__, buflen, parsed_len));
		}
	} else {
		/* print out a log after parsing */
		DHD_ELLOG(("%s", fmted_buf));
	}

	return parsed_len;
}

uint32
dhd_dbg_verboselog_printf(eldbg_cmn_t *dbg, prcd_event_log_hdr_t *plog_hdr,
	uint32 *log_ptr, uint32 logset, char *buf_to_write, uint32 buflen)
{
	uint16 count;
	char fmtstr_loc_buf[ROMSTR_SIZE] = { 0 };
	struct bcmstrbuf b;
	char ptm_fw_time[PTM_FW_TIME_LEN] = { 0 };
	char *raw_print_prefix = "EL";
	uint32 parsed_len = 0;

	if (plog_hdr->binary_payload == FALSE) {
		int ring_id = dbg_get_str_ring_id_from_set_num(logset);
		if ((ring_id == DEBUG_RING_ID_INVALID) ||
			!(CTL_LT_ALL_STR_IS_ON(ring_id, logset, control_logtrace[dbg->unit]) ||
				(buf_to_write != NULL))) {
			return parsed_len;
		}

		/* procesing string message */
		if ((CTL_LT_ALL_STR_IS_ON(ring_id, logset, control_logtrace[dbg->unit]) ||
			(buf_to_write != NULL)) && dbg->el_raw_info.fmts) {
			/* if parsing option is on and format string exist,
			 * print string message after parsing
			 */
			parsed_len = dhd_dbg_parsing_string_printf(dbg, plog_hdr,
				log_ptr, buf_to_write, buflen);
		} else {
			/* if parsing option is off or
			 * parsing option is on but no format string (el_raw_info.fmts)
			 * print only raw encoded string without parsing
			 */
			bcm_binit(&b, fmtstr_loc_buf, FMTSTR_SIZE);
			/* The 'hdr->count - 1' is dongle time */
			dhd_dbg_fw_time(dbg, log_ptr[plog_hdr->count - 1],
				ptm_fw_time, sizeof(ptm_fw_time));

			bcm_bprintf(&b, "%s %s: %d 0x%x",
				&ptm_fw_time[0],
				raw_print_prefix,
				plog_hdr->tag,
				plog_hdr->fmt_num_raw);

			for (count = 0; count < (plog_hdr->count - 1); count++) {
				bcm_bprintf(&b, " %x", log_ptr[count]);
			}
			/* raw format el printout */
			DHD_INFO(("%s, b=%s\n", __FUNCTION__, b.origbuf));
			DHD_ELLOG(("%s\n", b.origbuf));
		}
	} else if (CTL_LT_BIN_IS_ON(control_logtrace[dbg->unit]) &&
		/* buf_to_write is to parse string log only */
		(buf_to_write == NULL)) {
		/* procesing binary data */
		dhd_dbg_fw_time(dbg, log_ptr[plog_hdr->count - 1],
			ptm_fw_time, sizeof(ptm_fw_time));
		DHD_ELLOG(("%s %s:tag=%d len=%d fmt=0x%x",
			&ptm_fw_time[0],
			raw_print_prefix,
			plog_hdr->tag,
			plog_hdr->count,
			plog_hdr->fmt_num_raw));

		for (count = 0; count < (plog_hdr->count - 1); count++) {
			/* skip first line feed in case count 0 */
			if (count && (count % LOG_PRINT_CNT_MAX == 0)) {
				DHD_ELLOG(("\n\t%08x", log_ptr[count]));
			} else {
				DHD_ELLOG((" %08x", log_ptr[count]));
			}
		}
		DHD_ELLOG(("\n"));
	}

	return parsed_len;
}

static void
dhd_dbg_logtrace_process_payload(eldbg_cmn_t *dbg, char *data, uint datalen,
	dll_t *list_head)
{
	const uint32 log_hdr_len = sizeof(event_log_hdr_t);
	uint32 log_pyld_len;
	event_log_hdr_t *log_hdr;
	prcd_event_log_hdr_t prcd_log_hdr;
	loglist_item_t *log_item;

	/* start parsing from the tail of packet
	 * Sameple format of a meessage
	 * 001d3c54 00000064 00000064 001d3c54 001dba08 035d6ce1 0c540639
	 * 001d3c54 00000064 00000064 035d6d89 0c580439
	 * 0x0c580439 -- 39 is tag, 04 is count, 580c is format number
	 * all these uint32 values comes in reverse order as group as EL data
	 * while decoding we can only parse from last to first
	 * |<-                     datalen                     ->|
	 * |----(payload and maybe more logs)----|event_log_hdr_t|
	 * data                                  log_hdr
	 */
	dll_init(list_head);

	while (datalen > log_hdr_len) {
		log_hdr = (event_log_hdr_t *)(data + datalen - log_hdr_len);
		bzero(&prcd_log_hdr, sizeof(prcd_log_hdr));
		if (!dhd_dbg_process_event_log_hdr(log_hdr, &prcd_log_hdr)) {
			DHD_ERROR(("%s: wl%d: Error while parsing event log header\n",
				__FUNCTION__, dbg->unit));
		}

		/* skip zero padding at end of frame */
		if (prcd_log_hdr.tag == EVENT_LOG_TAG_NULL) {
			datalen -= log_hdr_len;
			continue;
		}
		/* Check argument count (for non-ecounter events only),
		 * any event log should contain at least
		 * one argument (4 bytes) for arm cycle count and up to 16
		 * arguments except EVENT_LOG_TAG_STATS which could use the
		 * whole payload of 256 words
		 */
		if (prcd_log_hdr.count == 0) {
			break;
		}

		/* if it is not binary data but argments is bigger than max #,
		 * do not hanldle it more
		 * to print binary data is controled by bit 2, CTL_LT_BIN_IS_ON(control_logtrace)
		 * in dhd_dbg_verboselog_printf()
		 */
		if ((prcd_log_hdr.binary_payload == FALSE) &&
			(prcd_log_hdr.count > MAX_NO_OF_ARG)) {
			break;
		}

		log_pyld_len = (prcd_log_hdr.count + prcd_log_hdr.ext_event_log_hdr) *
			DATA_UNIT_FOR_LOG_CNT;
		/* log data should not cross the event data boundary */
		if ((uint32)((char *)log_hdr - data) < log_pyld_len) {
			break;
		}
		/* skip 4 bytes time stamp packet */
		if (prcd_log_hdr.tag == EVENT_LOG_TAG_TS ||
			prcd_log_hdr.tag == EVENT_LOG_TAG_ENHANCED_TS) {
			datalen -= (log_pyld_len + log_hdr_len);
			continue;
		}
		if (!(log_item = MALLOC(dbg->osh, sizeof(*log_item)))) {
			DHD_ERROR(("%s allocating log list item failed\n",
				__FUNCTION__));
			break;
		}

		log_item->prcd_log_hdr = prcd_log_hdr;

		dll_insert(&log_item->list, list_head);
		datalen -= (log_pyld_len + log_hdr_len);
	}
}
#endif /* SHOW_LOGTRACE */

void
dhd_dbg_msgtrace_log_parser(dhd_pub_t *dhdp, void *event_data,
	uint datalen, bool msgtrace_hdr_present, uint32 msgtrace_seqnum)
{
	msgtrace_hdr_t *hdr;
	char *data;
	static uint32 seqnum_prev[OSL_DEV_TO_IFID_INVALID] = {0};
	uint unit;
	eldbg_ring_entry_t msg_hdr;
	struct tracelog_header *logentry_header;
	int ring_id = DEBUG_RING_ID_INVALID;
	bool event_log_max_sets_queried;
	uint32 event_log_max_sets;
	uint min_expected_len = 0;
	event_log_hdr_t *log_hdr = NULL;
	const uint32 log_hdr_len = sizeof(*log_hdr);
	uint8 el_hdr_type = 0;
	event_log_block_header_t *evtb_hdr = NULL;
	bool is_vsnprintf_str = FALSE;
	uint32 logset;

	/* store event_logset_queried and event_log_max_sets in local variables
	 * to avoid race conditions as they were set from different contexts(preinit)
	 */
	event_log_max_sets_queried = dhdp->event_log_max_sets_queried;
	/* Make sure queried is read first with wmb and then max_sets,
	 * as it is done in reverse order during preinit ioctls.
	 */

	OSL_SMP_WMB();
	event_log_max_sets = dhdp->event_log_max_sets;

	if (msgtrace_hdr_present)
		min_expected_len = (MSGTRACE_HDRLEN + EVENT_LOG_BLOCK_LEN);
	else
		min_expected_len = EVENT_LOG_BLOCK_LEN;

	/* log trace event consists of:
	 * msgtrace header
	 * event log block header
	 * event log payload
	 */
	if (!event_data || (datalen <= min_expected_len)) {
		DHD_ERROR(("%s: Not processing due to invalid event_data : %p or length : %d\n",
			__FUNCTION__, event_data, datalen));
		if (event_data && msgtrace_hdr_present) {
			dhd_prhex("event_data dump", (volatile uchar *)event_data, datalen,
				DHD_ERROR_VAL);
			evtb_hdr = (event_log_block_header_t *)((char *)event_data +
				MSGTRACE_HDRLEN);
			if (evtb_hdr) {
				DHD_PRINT(("EVENT_LOG_HDR[0x%x]: Set: 0x%08x length = %d\n",
					evtb_hdr->count, evtb_hdr->extra_hdr_info,
					evtb_hdr->pktlen));
			}
		} else if (!event_data) {
			DHD_ERROR(("%s: event_data is NULL, cannot dump prhex\n", __FUNCTION__));
		}

		return;
	}

	if (msgtrace_hdr_present) {
		hdr = (msgtrace_hdr_t *)event_data;
		data = (char *)event_data + MSGTRACE_HDRLEN;
		datalen -= MSGTRACE_HDRLEN;
		msgtrace_seqnum = ntoh32(hdr->seqnum);
	} else {
		data = (char *)event_data;
	}

	unit = dhdp->unit;
	if (unit >= OSL_DEV_TO_IFID_INVALID) {
		if (dhd_get_instance_base() != 0) {
			unit = dhdp->unit - dhd_get_instance_base();
		}
		if (unit >= OSL_DEV_TO_IFID_INVALID) {
			/* error handling for exception */
			return;
		}
	}
	if (dhd_dbg_msgtrace_seqchk(&seqnum_prev[unit], msgtrace_seqnum)) {
		return;
	}

	/* Store message to event log ring */

	/* init ring entry header */
	bzero(&msg_hdr, sizeof(eldbg_ring_entry_t));
	msg_hdr.type = DBG_RING_ENTRY_DATA_TYPE;

	if ((sizeof(*logentry_header) + datalen) > ELDBG_PAYLOAD_MAX_LEN) {
		DHD_ERROR(("%s:Payload len=%u exceeds max len\n", __FUNCTION__,
			((uint)sizeof(*logentry_header) + datalen)));
		goto exit;
	}

	/* Print sequence number, originating set and length of received event log buffer */
	evtb_hdr = (event_log_block_header_t *)data;
	is_vsnprintf_str = (evtb_hdr->extra_hdr_info &
		EVENT_LOG_BLOCK_SET_VSNPRINTF_MASK) ? TRUE : FALSE;
	logset = (evtb_hdr->extra_hdr_info & EVENT_LOG_SETID_MASK);
	DHD_MSGTRACE_LOG(("EVENT_LOG_HDR[%d]: Set: %d length = %d, is_vsnprintf_str %d\n",
		evtb_hdr->count, logset, evtb_hdr->pktlen, is_vsnprintf_str));

	if (logset >= event_log_max_sets) {
		DHD_ERROR(("%s logset: %d max: %d out of range queried: %d\n",
			__FUNCTION__, logset, event_log_max_sets, event_log_max_sets_queried));
	}

	if (is_vsnprintf_str) {
		/* process for formatted string type data via vsnprintf method */

		/* vsnprintf does not need to add logentry_header
		 * move pointer to actual data of string
		 */
		data += EVENT_LOG_BLOCK_HDRLEN;
		datalen -= EVENT_LOG_BLOCK_HDRLEN;

		/* fill actual data len of string to msg_hdr */
		/* use strnlen to avoid OOB read if data is not null-terminated within datalen */
		msg_hdr.len = (uint16)strnlen(data, datalen);

		/* strnlen returns datalen itself when no NUL was found in bounds; data is then
		 * not a valid C string, so reject it before it reaches "%s" consumers below
		 */
		if (msg_hdr.len == (uint16)datalen) {
			DHD_ERROR(("%s: string not null-terminated within len %u\n",
				__FUNCTION__, (uint)datalen));
			goto exit;
		}

		ring_id = dbg_get_str_ring_id_from_set_num(logset);
		if (ring_id == DEBUG_RING_ID_INVALID) {
			DHD_ERROR(("%s: invalid ring_id logset %d, ring_id %d\n",
				__FUNCTION__, logset, ring_id));
			goto exit;
		}

		/* push to ring */
		if (dbg_push_to_ring(dhdp->dbg, ring_id, &msg_hdr, data) != BCME_OK) {
			DHD_ERROR(("%s: push failed HL %d DL %d RID:%d\n",
				__FUNCTION__, msg_hdr.len, datalen, ring_id));
			goto exit;
		}

#ifdef SHOW_LOGTRACE
		/* print logs if control_logtrace is enabled for string */
		if (CTL_LT_ALL_STR_IS_ON(ring_id, logset, control_logtrace[unit])) {
			/* if string log bit is on, print the log to the console */
			DHD_ELLOG(("%s\n", data));
		}
#endif /* SHOW_LOGTRACE */

		/* do not need any process more if it is svnprintf method */
		return;
	}

	/* the codes below are process for encoding type data */

	/* process EVENT via event log framework */
	if (logset == EVENT_LOG_SET_POSTING_EVENT) {
		el_posting_event_t *el_event = (el_posting_event_t *)(data +
			EVENT_LOG_BLOCK_HDRLEN + sizeof(*logentry_header));

		switch (el_event->event_type) {
		case EL_POSTING_EVENT_TAF_LOG_DUMP_TRIGGER:
			/* print host console log to indicate TAF LOG DUMP TRIGGER */
			DHD_ERROR(("\n========== wl%d: TAF TRACE DUMP DONE via EVENT LOG"
				" (HOST)  =========\n\n", unit));
			break;
#ifdef SHOW_LOGTRACE
		case EL_POSTING_EVENT_CTL_LT_TAF_RT_UPDATE:
			if (el_event->data) {
				control_logtrace[unit] |= CTL_LT_PROC_READ_WAIT_DATA;
			} else {
				control_logtrace[unit] &= ~CTL_LT_PROC_READ_WAIT_DATA;
			}
			break;
#endif /* SHOW_LOGTRACE */
		}

		/* do nothing more */
		goto exit;
	}

	/* FW provides space to fill the value of logentry header
	 * copy event log block header to the next of logentry header
	 */
	*(event_log_block_header_t *)(data + sizeof(*logentry_header)) = *evtb_hdr;
	if (sizeof(*logentry_header) < sizeof(*evtb_hdr)) {
		DHD_ERROR(("%s: if logentry_header(%d) < evtb_hdr(%d), it needs memmove_s()\n",
			__FUNCTION__, (uint32)sizeof(*logentry_header),
			(uint32)sizeof(*evtb_hdr)));
		ASSERT(0);
	}

	/* fill logentry to empty slot */
	logentry_header = (struct tracelog_header *)data;
	logentry_header->magic_num = TRACE_LOG_MAGIC_NUMBER;
	logentry_header->buf_size = datalen - sizeof(*logentry_header);
	logentry_header->seq_num = msgtrace_seqnum;

	/* fill actual data len to msg_hdr */
	msg_hdr.len = datalen;

	/* update evt_hdr pointer */
	evtb_hdr = (event_log_block_header_t *)(data + sizeof(*logentry_header));

	/* move pointer to event log block */
	data += sizeof(*logentry_header);
	datalen -= sizeof(*logentry_header);

	/* find event log entry header from the end of buffer excluding logentry headers */
	if ((datalen - EVENT_LOG_BLOCK_HDRLEN) > log_hdr_len) {
		uint len = datalen;
		/* skip zero padding with 4 byte offset  at the end of block */
		while (len > log_hdr_len) {
			log_hdr = (event_log_hdr_t *)(data + len - log_hdr_len);
			if (log_hdr->tag == EVENT_LOG_TAG_NULL) {
				len -= log_hdr_len;
				continue;
			} else {
				break;
			}
		}
		el_hdr_type = log_hdr->fmt_num & DHD_EVENT_LOG_HDR_MASK;
	} else {
		DHD_ERROR(("%s invalid case - datalen %d < log_hdr_len %d\n",
			__FUNCTION__, datalen, (uint32)log_hdr_len));
		goto exit;
	}

	if (el_hdr_type == DHD_BI_EVENT_LOG_HDR) {
		ring_id = EVENT_LOG_BIN_RING_ID;
	} else {
		ring_id = dbg_get_str_ring_id_from_set_num(logset);
		if (ring_id == DEBUG_RING_ID_INVALID) {
			DHD_ERROR(("%s: encoding type invalid ring_id logset %d, ring_id %d\n",
				__FUNCTION__, logset, ring_id));
			goto exit;
		}
	}

	/* push to ring */
	if (dbg_push_to_ring(dhdp->dbg, ring_id, &msg_hdr, logentry_header) != BCME_OK) {
		DHD_ERROR(("push failed HL %d DL %d RID:%d\n",
			msg_hdr.len, datalen, ring_id));
		goto exit;
	}

#ifdef SHOW_LOGTRACE
	/* if control_logtrace is ON for str and binary, start parsing event log block */
	if (CTL_LT_IS_ON(control_logtrace[unit])) {
		/* data ponter indicates event log block header */
		(void)dhd_dbg_event_log_block_parser(dhdp->dbg, data, datalen, NULL, FALSE);
	}
#endif /* SHOW_LOGTRACE */

exit:
	/* do nothing more */
	return;
}

uint32
dhd_dbg_event_log_block_parser(void *dbg_hdl, char *data, uint32 datalen,
	ring_parser_info_t *el_ring_parser, bool strip_elb_hdr)
{
	dll_t list_head, *cur;
	prcd_event_log_hdr_t *plog_hdr;
	loglist_item_t *log_item;
	bool dll_inited = FALSE;
	uint32 all_parsed_len = 0;
	uint32 parsed_len = 0;
	uint32 logset;
	eldbg_cmn_t *dbg = dbg_hdl;
	uint32 min_datalen = 0;
	/* data ponter indicates event log block header */
	event_log_block_header_t *evtb_hdr;

	if ((dbg_hdl == NULL) || (data == NULL)) {
		DHD_ERROR(("%s: invalid null pointer %p, %p\n", __FUNCTION__, dbg_hdl, data));
		return 0;
	}
	if (strip_elb_hdr) {
		min_datalen = sizeof(struct tracelog_header) + EVENT_LOG_BLOCK_LEN;
	} else {
		min_datalen = EVENT_LOG_BLOCK_LEN;
	}
	if (datalen < min_datalen) {
		DHD_ERROR(("%s: datalen(%d) is too small (min len = %d)\n", __FUNCTION__,
			datalen, min_datalen));
		return 0;
	}
	if (strip_elb_hdr) {
		data += sizeof(struct tracelog_header);
		datalen -= sizeof(struct tracelog_header);
	}
	evtb_hdr = (event_log_block_header_t *)data;

	/* get SET value of the block */
	logset = (evtb_hdr->extra_hdr_info & EVENT_LOG_SETID_MASK);

	DHD_INFO(("%s: logset %d, pktlen %d, count %d, extra 0x%x\n", __FUNCTION__,
		logset, evtb_hdr->pktlen, evtb_hdr->count, evtb_hdr->extra_hdr_info));

	/* make list for each logs from one event log block */
	dhd_dbg_logtrace_process_payload(dbg, data, datalen, &list_head);

	dll_inited = TRUE;
	/* process to handle each log in the list */
	while (!dll_empty(&list_head)) {
		cur = dll_head_p(&list_head);

		log_item = (loglist_item_t *)container_of(cur, loglist_item_t, list);

		plog_hdr = &log_item->prcd_log_hdr;

		if (el_ring_parser == NULL) {
			/* it is to print parsed logs after parsing the data from dongle */
			(void)dhd_dbg_verboselog_handler(dbg, plog_hdr,	logset,
				(uint32 *)data, NULL, 0);

		} else {
			/* it is to write parsed logs to buf after parsing the data in the ring */
			parsed_len = dhd_dbg_verboselog_handler(dbg, plog_hdr, logset,
				(uint32 *)data,
				(el_ring_parser->parser_buf + el_ring_parser->parser_pos),
				(el_ring_parser->parser_buflen - el_ring_parser->parser_pos));

			/* update position to parse & save the next encoded log */
			el_ring_parser->parser_pos += parsed_len;
			all_parsed_len += parsed_len;

			DHD_INFO(("%s: parsed len %d, pos %d, remained len %d\n",
				__FUNCTION__, parsed_len, el_ring_parser->parser_pos,
				(el_ring_parser->parser_buflen - el_ring_parser->parser_pos)));
		}

		dll_delete(cur);
		MFREE(dbg->osh, log_item, sizeof(*log_item));
	}

	/* mostly log_item is freed in the while loop above.
	 * while loop below is to prevent any free missing
	 */
	while (dll_inited && (!dll_empty(&list_head))) {
		cur = dll_head_p(&list_head);
		GCC_DIAGNOSTIC_PUSH_SUPPRESS_CAST();
		log_item = (loglist_item_t *)container_of(cur, loglist_item_t, list);
		GCC_DIAGNOSTIC_POP();

		dll_delete(cur);
		MFREE(dbg->osh, log_item, sizeof(*log_item));
	}

	return all_parsed_len;
}
#else /* !SHOW_LOGTRACE */
static INLINE void dhd_dbg_verboselog_handler(eldbg_cmn_t *dbg, prcd_event_log_hdr_t *plog_hdr,
	uint32 logset, uint32* data, char *buf_to_write, uint32 buflen) {};
INLINE void dhd_dbg_msgtrace_log_parser(dhd_pub_t *dhdp, void *event_data,
	uint datalen, bool msgtrace_hdr_present, uint32 msgtrace_seqnum) {};
#endif /* SHOW_LOGTRACE */

void
dhd_dbg_trace_evnt_handler(dhd_pub_t *dhdp, void *event_data, uint datalen)
{
	msgtrace_hdr_t *hdr;

	/* validate before dereferencing hdr to avoid NULL deref / OOB read */
	if (event_data == NULL || datalen < sizeof(msgtrace_hdr_t)) {
		DHD_DBGIF(("%s: event_data too short for msgtrace_hdr_t (datalen=%u)\n",
			__FUNCTION__, datalen));
		return;
	}

	hdr = (msgtrace_hdr_t *)event_data;

	if (hdr->version != MSGTRACE_VERSION) {
		DHD_DBGIF(("%s unsupported MSGTRACE version, dhd %d, dongle %d\n",
			__FUNCTION__, MSGTRACE_VERSION, hdr->version));
		return;
	}

	if (hdr->trace_type == MSGTRACE_HDR_TYPE_MSG)
		dhd_dbg_msgtrace_msg_parser(event_data, datalen);
	else if (hdr->trace_type == MSGTRACE_HDR_TYPE_LOG)
		dhd_dbg_msgtrace_log_parser(dhdp, event_data, datalen, TRUE, 0);
}

#ifdef SHOW_LOGTRACE
/*
 * dhd_dbg_flush_event_log : flush FD's SET buffer
 */
static void
dhd_dbg_flush_event_log(dhd_pub_t *dhdp, uint8 set_num, bool is_iovar)
{
	wl_el_set_params_t set_pars;
	char *cmd = "event_log_get";
	char iovbuf[WLC_IOCTL_SMLEN] = { 0 };

	/* check busstate before sending cmd */
	if (dhdp->busstate == DHD_BUS_DOWN) {
		DHD_ERROR(("%s failed due to bus down.\n", __FUNCTION__));
		return;
	}

	bzero(&set_pars, sizeof(set_pars));
	set_pars.set = set_num;

	if (!bcm_mkiovar(cmd, (char *)&set_pars, sizeof(set_pars), iovbuf, sizeof(iovbuf))) {
		DHD_ERROR(("%s mkiovar failed\n", __FUNCTION__));
		return;
	}

	if (is_iovar) {
		if (dhd_wl_ioctl_cmd(dhdp, WLC_SET_VAR, iovbuf, sizeof(iovbuf), TRUE, 0)) {
			DHD_ERROR(("%s event_log_get failed (iovar)\n", __FUNCTION__));
		}
	} else {
		DHD_LOCK(dhdp);
		if (dhd_wl_ioctl_cmd(dhdp, WLC_SET_VAR, iovbuf, sizeof(iovbuf), TRUE, 0)) {
			DHD_ERROR(("%s event_log_get failed\n", __FUNCTION__));
		}
		DHD_UNLOCK(dhdp);
	}
}

/*
 * dhd_dbg_dump_event_log : dump all event log in FD and proc fs
 */
void
dhd_dbg_dump_event_log(dhd_pub_t *dhdp, uint16 signature, bool is_iovar)
{
	/* flush all SET buf of FD to proc fs before dump */
	dhd_dbg_flush_event_log(dhdp, EVENT_LOG_GET_FLUSH_ALL_SETS, is_iovar);

	/* dump event log data to the file */
	dbg_dump_event_log(dhdp->dbg, signature);
}
#endif /* SHOW_LOGTRACE */
