/*
 * Cevent daemon utils
 *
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
 *
 * $Id: ceventd_utils.c 862509 2025-10-15 08:32:13Z $
 */

#include "ceventd.h"
#include <errno.h>
#include <bcmendian.h>

/* default verbosity */
CA_VERBOSE ca_d_verbose = CA_VERBOSE_ERR;

/* Tx Health check module id's.
 * Used in enum to string conversion
 */
static const char *wlc_hc_module_name[WL_HC_DD_MAX] =
	{ HC_MODULE_NAME_ARRAY_INITIALIZER };

/* for argument list, see CA_LOG_EXT; DELIM is the delimiter string between columns */
#define CA_LOG_DELIM(DELIM, cwksp, ca_ts, ifname, sta, flags, status, reason, auth, \
		at, dir, hd, fmt, arg...) do { if (cwksp->out) { \
	if ((cwksp->num_logs % CA_OUT_HEAD_FACTOR) == 0) { \
		cwksp->out_size += fprintf(cwksp->out, \
			"CEVENTD[%d]: %-8s" DELIM "%-8s" DELIM "%-17s" DELIM "%5s" DELIM "%4s"\
			DELIM "%4s" DELIM "%4s"DELIM "%-8s" DELIM "%-3s" DELIM "%-24s" DELIM \
			"[CE: %2s" DELIM "%3s" DELIM "%-19s" DELIM "%2s" DELIM "%-19s" DELIM "%6s" \
			DELIM "%-8s]\n", (cwksp)->pid, \
			"TIME(ms)", "IfName", "Sta_MAC", "Flags", "Stts", \
			"Rsn", "Auth", "At", "Dir", "Header", \
			"VE", "Len", "Type", "DO", "SubType", "Flags", "CE_TS_ms"); \
	} \
	cwksp->out_size += fprintf(cwksp->out, \
		"CEVENTD[%d]: %08llu" DELIM "%-8s" DELIM "%-17s" DELIM "%05d" DELIM "%04d" \
		DELIM "%04d" DELIM "%04d" DELIM "%-8s" DELIM "%-3s" DELIM "%-24s" \
		DELIM "" fmt "\n", \
		(cwksp)->pid, ca_ts, ifname, sta, flags, status, \
		reason, auth, at, dir, hd, \
		##arg); \
} \
if (cwksp->log_syslogd == 1 ) { /* in syslog case, ident and pid are added through openlog */ \
	syslog(LOG_NOTICE, \
		"%08llu" DELIM "%-8s" DELIM "%-17s" DELIM "%5d" DELIM "%04d" \
		DELIM "%04d" DELIM "%04d" DELIM "%-8s" DELIM "%-3s" DELIM "%-24s" \
		DELIM "" fmt " ", \
		ca_ts, ifname, sta, flags, status, reason, \
		auth, at, dir, hd, \
		##arg); \
} \
if (cwksp->log_console == 1) { \
	printf("CEVENTD[%d]: %08llu" DELIM "%-8s" DELIM "%-17s" DELIM "%5d" DELIM "%04d" \
		DELIM "%04d" DELIM "%04d" DELIM "%-8s" DELIM "%-3s" DELIM "%-24s" \
		DELIM "" fmt "\n", \
		(cwksp)->pid, ca_ts, ifname, sta, flags, status, \
		reason, auth, at, dir, hd, \
		##arg); \
} (cwksp)->recent_event_ts = ca_ts; } while (0)

/* Logs event details into cwksp->out file stream (which could be stdout).
 * Also adds number of characters printed to cwksp->out_size.
 * Params:
 *   ca_wksp_t * cwksp	: workspace pointer
 *   uint64 ca_ts	: cevent/application's event receive time stamp (in ms)
 *   char * ifname	: interface name (eg. eth0, wl0.1, wds0.1.3)
 *   sta		: STA MAC address
 *   int16 flags	: flags in event (if any)
 *   int32 status	: status code in event (if any)
 *   int32 reason	: reason code in event (if any)
 *   int32 auth		: auth type in event (if any)
 *   char * at		: event is from module (eg. driver, nas, eapd, ...)
 *   char * dir		: direction of frame in driver/app - Tx/Rx/None.
 *   char * hd		: heading string (eg. M1, G1, PTK-INS, ...)
 *   fmt		: format specifier for any extra arguments in 'arg...' (if present else "")
 *   arg...		: optional additional arguments to be printed as per 'fmt'
 */
#define CA_LOG_EXT(cwksp, ca_ts, ifname, sta, flags, status, reason, \
	       auth, at, dir, hd, fmt, arg...) do { \
	if (cwksp->log_type == CA_LOG_TYPE_SSV) { \
		CA_LOG_DELIM(" ", cwksp, ca_ts, ifname, sta, flags, status, reason, auth, \
				at, dir, hd, fmt, ##arg); \
	} else if (cwksp->log_type == CA_LOG_TYPE_CSV) { \
		CA_LOG_DELIM(", ", cwksp, ca_ts, ifname, sta, flags, status, reason, auth, \
				at, dir, hd, fmt, ##arg); \
	} \
	if ((cwksp->num_logs % CA_OUT_FLUSH_FACTOR) == 0) { \
		fflush(cwksp->out); \
	} \
	if (cwksp->out != stdout && cwksp->out_size > cwksp->out_limit) { \
		ca_out_file_reinit(cwksp); \
	} \
	cwksp->num_logs ++; \
} while (0)

/* for argument list, see CA_LOG_EXT */
#define CA_LOG(cwksp, ca_ts, ifname, sta, flags, status, reason, auth, at, dir, hd) \
	CA_LOG_EXT(cwksp, ca_ts, ifname, sta, flags, status, reason, auth, at, dir, hd, "")

static char cevent_log_limit = 0;

/* for argument list, see CA_LOG_EXT , last additional argument here is wl_cevent_t pointer */
#define CA_LOG_CE(cwksp, ca_ts, ifname, sta, flags, status, reason, auth, at, dir, hd, ce) do { \
	char *yhd = ((NULL != (void *)(hd)) && (hd)[0]) ? (hd) : \
			(CEVENT_MT2STR((ce)->type, (ce)->msgtype)); \
	char xhd[BUFSZ] = {0}, ce_data_hex[BUFSZ] = {0}; \
	uint16 ce_data_len = CEVENT_DATA_LEN(ce); \
	snprintf(xhd, sizeof(xhd), "%s%s", yhd, \
			CEVENT_D2C_D2CFLSTR((ce)->type, (ce)->msgtype, (ce)->flags)); \
	CA_HEXDUMP_SNPRINTF(ce_data_hex, sizeof(ce_data_hex), CEVENT_DATA(ce), \
			MIN(ce_data_len, sizeof(ce_data_hex)/2)); \
	if (cevent_log_limit) { \
		char xhd_sta[BUFSZ + ETHER_ADDR_STR_LEN] = {0}; \
		snprintf(xhd_sta, sizeof(xhd_sta), "%s%s %-17s", yhd, \
			CEVENT_D2C_D2CFLSTR((ce)->type, (ce)->msgtype, (ce)->flags), sta); \
		if (strncmp(xhd_sta, cwksp->prev_xhd_sta, sizeof(xhd_sta)) == 0) { \
			cwksp->print_count++; \
		} \
		else { \
			if ((cwksp->print_count >= CA_PRINT_LIMIT) && \
					(cwksp->print_count % CA_WARNING_PRINT_LIMIT != 0)) { \
				char prev_xhd[BUFSZ] = {0}, prev_sta[ETHER_ADDR_STR_LEN] = {0}; \
				sscanf(cwksp->prev_xhd_sta, "%s %17s", prev_xhd, prev_sta); \
				if (cwksp->log_type == CA_LOG_TYPE_SSV) { \
					CA_LOG_EXT(cwksp, (ce)->timestamp, \
						ifname, prev_sta, flags, status, \
						reason, auth, at, dir, prev_xhd, \
						"total %d occurrences of %s truncated", \
						cwksp->print_count, \
						prev_xhd); \
				} else if (cwksp->log_type == CA_LOG_TYPE_CSV) { \
					CA_LOG_EXT(cwksp, (ce)->timestamp, \
						ifname, prev_sta, flags, status, \
						reason, auth, at, dir, prev_xhd, \
						"total %d occurrences of %s truncated", \
						cwksp->print_count, \
						prev_xhd); \
				} \
				cwksp->print_count = 0; \
			} \
		} \
		strncpy(cwksp->prev_xhd_sta, xhd_sta, sizeof(cwksp->prev_xhd_sta)); \
	} \
	if ((cevent_log_limit && (cwksp->print_count < CA_PRINT_LIMIT)) || !cevent_log_limit) { \
		if (cwksp->log_type == CA_LOG_TYPE_SSV) { \
			CA_LOG_EXT(cwksp, (ce)->timestamp, ifname, sta, flags, status, \
				reason, auth, at, dir, xhd, \
				"[CE: %2u %3u %3u/0x%04X/%-8s %2u " \
				"%3u/0x%04X/%-8s 0x%04X %08llu] {CE_DATA-%04uBytes:%s%s}", \
				(ce)->version, (ce)->length, (ce)->type, (ce)->type, \
				(CEVENT_TYPE2STR((ce)->type)), \
				(ce)->data_offset, (ce)->msgtype, (ce)->msgtype, \
				(CEVENT_MT2STR((ce)->type, (ce)->msgtype)), \
				(ce)->flags, (ce)->timestamp, ce_data_len, ce_data_hex, \
				(ce_data_len > ((BUFSZ)/2 - 1) ? "..." : "")); \
		} else if (cwksp->log_type == CA_LOG_TYPE_CSV) { \
			CA_LOG_EXT(cwksp, (ce)->timestamp, ifname, sta, flags, status, \
				reason, auth, at, dir, xhd, \
				"[CE: %2u, %3u, %3u/0x%04X/%-8s, %2u, " \
				"%3u/0x%04X/%-8s, 0x%04X, %08llu] {CE_DATA-%04uBytes:%s%s}", \
				(ce)->version, (ce)->length, (ce)->type, (ce)->type, \
				(CEVENT_TYPE2STR((ce)->type)), \
				(ce)->data_offset, (ce)->msgtype, (ce)->msgtype, \
				(CEVENT_MT2STR((ce)->type, (ce)->msgtype)), \
				(ce)->flags, (ce)->timestamp, ce_data_len, ce_data_hex, \
				(ce_data_len > ((BUFSZ)/2 - 1) ? "..." : "")); \
		} \
	} \
	else if (cevent_log_limit && (cwksp->print_count % CA_WARNING_PRINT_LIMIT == 0)) { \
		if (cwksp->log_type == CA_LOG_TYPE_SSV) { \
			CA_LOG_EXT(cwksp, (ce)->timestamp, ifname, sta, flags, status, \
				reason, auth, at, dir, xhd, \
				"%d occurrences of %s truncated", CA_WARNING_PRINT_LIMIT, xhd); \
		} else if (cwksp->log_type == CA_LOG_TYPE_CSV) { \
			CA_LOG_EXT(cwksp, (ce)->timestamp, ifname, sta, flags, status, \
				reason, auth, at, dir, xhd, \
				"%d occurrences of %s truncated", CA_WARNING_PRINT_LIMIT, xhd); \
		} \
	} \
} while (0)

static char *cevent_type_str[] = {
	"CE_CTRL",
	"CE_D2C",
	"CE_A2C",
	"CE_E2C",
	"CE_D2A",
	"CE_A2D",
};
#define CEVENT_TYPE2STR(T)	(((T) >= 0 && (T) < CEVENT_TYPE_LAST) ? \
				cevent_type_str[T] : "--")

static char *cevent_d2c_mt_str[] = {
	"AUTH_TX",		/* 0 */
	"ASSOC_TX",		/* 1 */
	"EAP_TX",		/* 2 */
	"DISASSOC_TX",		/* 3 */
	"DEAUTH_TX",		/* 4 */
	"PROREQ_TX",		/* 5 */
	"PRORSP_TX",		/* 6 */
	"ST_TX_LAST",		/* 7 */

	"AUTH_RX",		/* 8 */
	"ASSOC_RX",		/* 9 */
	"EAP_RX",		/* 10 */
	"DISASSOC_RX",		/* 11 */
	"DEAUTH_RX",		/* 12 */
	"PROREQ_RX",		/* 13 */
	"PRORSP_RX",		/* 14 */
	"ST_RX_LAST",		/* 15 */

	"IF",			/* 16 */
	"BTM_REQ",		/* 17 */
	"BTM_RESP",		/* 18 */
	"BTM_QUERY",		/* 19 */

	"ARP_TX",		/* 20 */
	"ARP_RX",		/* 21 */
	"DHCP_TX",		/* 22 */
	"DHCP_RX",		/* 23 */
	"HEALTHCHECK",		/* 24 */
	"ST_LAST"		/* 25 */
};

char * cevent_d2c_tx_flag_str[] = {"_QUEUED", "_SUCCESS", "_FAIL", "_READY"};

#define CEVENT_D2C_TX_FLAG_STR(FL) ((FL) >= 0 && (FL) <= CEVENT_D2C_FLAG_READY ? \
		cevent_d2c_tx_flag_str[FL] : "")

#define CEVENT_D2C_D2CFLSTR(T, MT, FL)	(((T) != CEVENT_TYPE_D2C || (MT) >= CEVENT_D2C_MT_TX_LAST) \
		? "" : CEVENT_D2C_TX_FLAG_STR((FL) & 0xFFu))

static char *cevent_a2c_mt_str[] = {
	"PTK_INSTALL",
	"GTK_INSTALL",
	"M1_RX",
	"M1_TX",
	"M2_RX",
	"M2_TX",
	"M3_RX",
	"M3_TX",
	"M4_RX",
	"M4_TX",
	"TIMEOUT",
	"ACS_CH_SW_REASON",
	"BTM_REQ",
	"BTM_BRUTE_FORCE",
	"SAE_AUTH_COMMIT_TX",
	"SAE_AUTH_COMMIT_RX",
	"SAE_AUTH_CONFIRM_TX",
	"SAE_AUTH_CONFIRM_RX",
	"LAST",
};

#define CEVENT_A2C_MT2STR(MT)	(((MT) >= 0 && (MT) < CEVENT_A2C_MT_LAST) ?	\
				cevent_a2c_mt_str[MT] : "--")

#define CEVENT_D2C_MT2STR(MT)	(((MT) >= 0 && (MT) < CEVENT_D2C_MT_LAST) ? \
				cevent_d2c_mt_str[MT] : "--")

#define CEVENT_MT2STR(T, MT) (((T) == CEVENT_TYPE_D2C) ? CEVENT_D2C_MT2STR(MT) : \
				(((T) == CEVENT_TYPE_A2C) ? CEVENT_A2C_MT2STR(MT) :	\
				("--")))
static char *cevent_subtype_str[] = {
	"NAS",
	"WPS",
	"WAI",
	"DCS",
	"MEVENT",
	"BSD",
	"SSD",
	"DRSDBD",
	"ASPM",
	"VISDCOLL",
	"CEVENT",
	"EVENTD",
	"EAPD",
	"PBCD",
	"HOSTAPD",
	"WPASUPP",
	"WBD",
	"ACSD",
	"DRIVER",
	"LAST",
};
#define CEVENT_ST2STR(ST)	(((ST) >= 0 && (ST) < CEVENT_ST_LAST) ?	\
				cevent_subtype_str[ST] : "--")

/* prune reason codes */
char *ca_prune_str[] = {
	"PRUNE_UNKNOWN",	/* DUMMY */
	"ERR_ENCR_MISMATCH",	/* encryption mismatch */
	"ERR_BCAST_BSSID",	/* AP uses a broadcast BSSID */
	"ERR_MAC_DENY",		/* STA's MAC addr is in AP's MAC deny list */
	"ERR_MAC_NA",		/* STA's MAC addr is not in AP's MAC allow list */
	"ERR_REG_PASSV",	/* AP not allowed due to regulatory restriction */
	"ERR_SPCT_MGMT",	/* AP does not support STA locale spectrum mgmt */
	"ERR_RADAR",		/* AP is on a radar channel of STA locale */
	"ERR_RSN_MISMATCH",	/* STA does not support AP's RSN */
	"ERR_NO_COMMON_RATES",	/* No rates in common with AP */
	"ERR_BASIC_RATES",	/* STA does not support all basic rates of BSS */
	"ERR_CCXFAST_PREVAP",	/* CCX FAST ROAM: prune previous AP */
	"ERR_CIPHER_NA",	/* BSS's cipher not supported */
	"ERR_KNOWN_STA",	/* AP is already known to us as a STA */
	"ERR_CCXFAST_DROAM",	/* CCX FAST ROAM: prune unqualified AP */
	"ERR_WDS_PEER",		/* AP is already known to us as a WDS peer */
	"ERR_QBSS_LOAD",	/* QBSS LOAD - AAC is too low */
	"ERR_HOME_AP",		/* prune home AP */
	"ERR_AP_BLOCKED",	/* prune blocked AP */
	"ERR_NO_DIAG_SUPPORT",	/* prune due to diagnostic mode not supported */
	"ERR_AUTH_RESP_MAC",	/* suppress auth resp by MAC filter */
};

static char *ca_eap_code_str[] = {
	"INDEX_ZERO",
	"EAP_REQ",
	"EAP_RESP",
	"EAP_SUCCESS",
	"EAP_FAILURE"
};

#define CA_EAP_CODE2STR(C)	(((C) > 0 && (C) <= (EAP_FAILURE))	? \
					ca_eap_code_str[C] : "--")

/* BTM response reason string */
char *ca_btm_resp_str[] = {
	"BTM_RESP_ACCEPT",		/* BTM respone accept */
	"BTM_RESP_REJECT",		/* BTM response reason reject unspecifed */
	"BTM_RESP_REJ_INSUFF_BCN",	/* BTM response reason reject insuff beacon/probe resp */
	"BTM_RESP_REJ_INSUFF_CAP",	/* BTM response reason reject insuff capacity from all */
	"BTM_RESP_REJ_BSS_TERM_UNDES",	/* BTM response reason reject BSS termination undesired */
	"BTM_RESP_REJ_BSS_TERM_DELAY",  /* BTM response reason reject BSS termination delay req */
	"BTM_RESP_REJ_STA_BSS_LIST",	/* BTM response reason reject STA BSS list provided */
	"BTM_RESP_REJ_NO_SUITABLE_BSS",	/* BTM response reason reject no suitable BSS trans list */
	"BTM_RESP_REJ_LEAVING_ESS",	/* BTM response reason reject leaving ESS */
};

#if defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"
#endif

static int ca_identify_a2d_d2a(ca_wksp_t *cwksp, wl_cevent_t  *ce, char *pheader, size_t hsz,
		char *pat, size_t asz);
static int ca_identify_a2c(ca_wksp_t *cwksp, wl_cevent_t *ce, uint32 reason, char *pheader,
		size_t hsz);
static int ca_identify_d2c_reason(ca_wksp_t *cwksp, wl_cevent_t *ce, uint32 reason, char *pheader,
		size_t hsz, uint32 *flags);
static int ca_identify_bcm_event(ca_wksp_t *cwksp, uint32 be_event_type, char *pheader, size_t hsz);
static int ca_identify_prune(ca_wksp_t *cwksp, uint32 reason, char *pheader, size_t hsz);
static int ca_process_eapd_pkt(ca_wksp_t *cwksp, int bytes, uint64 ca_ts);
static int ca_process_eapd_sock(ca_wksp_t *cwksp);
static int ca_process_cli_pkt(ca_wksp_t *cwksp, int32 sz_req, uint32 *sz_rsp);
static int ca_process_cli_sock(ca_wksp_t *cwksp);

static int ca_identify_eapol(ca_wksp_t *cwksp, wl_cevent_t *ce, eapol_header_t *eapol,
		char *pheader, size_t hsz);
static int ca_identify_eapol_keys(ca_wksp_t *cwksp, wl_cevent_t *ce, eapol_header_t *eapol,
		char *pheader, size_t hsz);
static int ca_identify_eap_code(ca_wksp_t *cwksp, wl_cevent_t *ce, eapol_header_t *ce_eapol,
		char *pheader, size_t hsz);
static void ca_identify_eap_type(ca_wksp_t *cwksp, wl_cevent_t *ce, eapol_header_t *eapol,
		char *pheader, size_t hsz);
static int ca_identify_wps_msg_type(uint8 wps_msg_type, char* pheader, size_t hsz);
static void ca_handle_healthcheck_debug_data(wl_cevent_t *ce, char *pheader,
	size_t hsz, uint32 *flags);

static void ca_hc_stall_module_bitset(char stall_module, uint32 *flags);
static void ca_hc_stall_type_bitset(char stall_type, uint32 *flags);

/* opens a new out file */
int
ca_out_file_init(ca_wksp_t *cwksp)
{
	FILE * out = NULL;

	if (!cwksp) {
		CA_ERR("called with null cwksp\n");
		return BCME_ERROR;
	}

	out = fopen(cwksp->out_path, "a");

	if (out) {
		CA_DBG("opened file %s\n", cwksp->out_path);
		cwksp->out = out;
		fseek(out, 0, SEEK_END);
		cwksp->out_size = ftell(out);
		CA_DBG("file %s is of size %u bytes\n",
				cwksp->out_path, cwksp->out_size);
	} else {
		CA_ERR("error opening %s, using stdout\n", cwksp->out_path);
		fprintf(stderr, "error opening %s, using stdout\n", strerror(errno));
		cwksp->out = stdout;
	}

	return BCME_OK;
}

/* moves out file (if any) to backup on crossing limit and opens a new out file */
int
ca_out_file_reinit(ca_wksp_t *cwksp)
{
	if (!cwksp || !cwksp->out || cwksp->out == stdout) {
		CA_ERR("called with incorrect params\n");
		return BCME_ERROR;
	}

	fclose(cwksp->out);

	CA_DBG("size %d, limit %d\n", cwksp->out_size,
			cwksp->out_limit);
#ifndef RDKB
	if (cwksp->out_size > cwksp->out_limit) {
		CA_DBG("moving file '%s' to '%s'\n", cwksp->out_path,
			cwksp->out_bak_path);
		/* backup on the same mountpoint/fs */
		if (rename(cwksp->out_path, cwksp->out_bak_path) < 0) {
			CA_ERR("failed to rename file '%s' to '%s'\n", cwksp->out_path,
					cwksp->out_bak_path);
		}
	}
#endif /* RDKB */

	return ca_out_file_init(cwksp);
}

/* deletes any existing out file and opens a new out file */
int
ca_out_file_flush(ca_wksp_t *cwksp)
{
	if (!cwksp || !cwksp->out || cwksp->out == stdout) {
		CA_ERR("called with incorrect params\n");
		return BCME_ERROR;
	}

	fclose(cwksp->out);
	(void) remove(cwksp->out_path);
	(void) remove(cwksp->out_bak_path);

	return ca_out_file_init(cwksp);
}

int
ca_cli_init(ca_wksp_t *cwksp)
{
	unsigned int port = CA_CLI_SERVER_PORT;
	int reuse = 1;
	struct sockaddr_in saddr = {0};

	if ((cwksp->cli_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		CA_ERR("cli: unable to open server socket: %d/%s\n", errno, strerror(errno));
		goto c_exit0;
	}

	if (setsockopt(cwksp->cli_fd, SOL_SOCKET, SO_REUSEADDR,
		(char*)&reuse, sizeof(reuse)) < 0) {
		CA_ERR("cli: unable to setsockopt to server socket %d\n", cwksp->cli_fd);
		goto c_exit1;
	}

	/* bind loopback socket to communicate with CLI client */
	memset(&saddr, 0, sizeof(struct sockaddr_in));
	saddr.sin_family = AF_INET;
	saddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	saddr.sin_port = htons(port);
	if (bind(cwksp->cli_fd, (struct sockaddr *)&saddr, sizeof(saddr)) < 0) {
		CA_ERR("cli: unable to bind to socket %d err %d/%s\n", cwksp->cli_fd,
				errno, strerror(errno));
		goto c_exit1;
	}

	if (listen(cwksp->cli_fd, CA_CLI_SOCKET_BACKLOG) < 0) {
		CA_ERR("cli: socket listen failed: %d/%s\n", errno, strerror(errno));
		goto c_exit1;
	}

	CA_DBG("cli: opened loopback socket %d\n", cwksp->eapd_fd);
	return BCME_OK;

	/* error handling */
c_exit1:
	close(cwksp->cli_fd);

c_exit0:
	cwksp->cli_fd = CA_DEFAULT_FD;
	CA_ERR("cli: failed to open socket\n");
	return errno;
}

int
ca_cli_deinit(ca_wksp_t *cwksp)
{
	if (cwksp->cli_fd != CA_DEFAULT_FD) {
		CA_MSG("cli: close  socket %d\n", cwksp->cli_fd);
		close(cwksp->cli_fd);
		cwksp->cli_fd = CA_DEFAULT_FD;
	}

	return BCME_OK;
}

static int
ca_fill_status(ca_wksp_t *cwksp, char *str, size_t size)
{

	cwksp->out_path[sizeof(cwksp->out_path) - 1]  = '\0';
	cwksp->out_bak_path[sizeof(cwksp->out_bak_path) - 1]  = '\0';
	return CA_SNPRINTF_1(str, size, "Status\n"
			"\ttick: %ds\n"
			"\tpid: %d\n"
			"\tflags: 0x%04X\n"
			"\tlog type: %u\n"
			"\tnumber of logs done: %u\n"
			"\toutput file path: %s\n"
			"\toutput backup path: %s\n"
			"\toutput file limit: %d bytes\n"
			"\teapd socket fd: %d\n"
			"\tcli socket fd: %d\n"
			"\trecent event timestamp: %llums\n"
			"\twatchdog timestamp: %llums\n",
			cwksp->tick,
			cwksp->pid,
			cwksp->flags,
			cwksp->log_type,
			cwksp->num_logs,
			cwksp->out_path,
			cwksp->out_bak_path,
			cwksp->out_limit,
			cwksp->eapd_fd,
			cwksp->cli_fd,
			cwksp->recent_event_ts,
			cwksp->watchdog_ts);
}

/* parse command in pkt_cli_req buffer and reply with response in the pkt_cli_rsp buffer */
static int
ca_process_cli_pkt(ca_wksp_t *cwksp, int32 sz_req, uint32 *p_sz_rsp)
{
	char *req_buf = (char *) cwksp->pkt_cli_req;
	const uint16 req_buf_max = sizeof(cwksp->pkt_cli_req);
	char *rsp_buf = (char *) cwksp->pkt_cli_rsp;
	const uint16 rsp_buf_max = sizeof(cwksp->pkt_cli_rsp);
	ca_cli_hdr_t *req_hdr = (ca_cli_hdr_t *) req_buf;
	ca_cli_hdr_t *rsp_hdr = (ca_cli_hdr_t *) rsp_buf;
	int rem_len, data_len, ret;

	if (!cwksp || sz_req < 0 || sz_req > req_buf_max || !p_sz_rsp) {
		return BCME_ERROR;
	}

	*p_sz_rsp = 0;
	cwksp->pkt_cli_rsp[0] = '\0';

	/* sanity check request header */
	if (sz_req < (int32)sizeof(*req_hdr) || req_hdr->mag != CA_CLI_MAG ||
			req_hdr->ver != CA_CLI_VER || req_hdr->len < sizeof(*req_hdr) ||
			req_hdr->fixed_len < sizeof(*req_hdr) || sz_req < req_hdr->len ||
			req_hdr->act < 0 || req_hdr->act >= CA_ACT_LAST ||
			(req_hdr->flags & CA_CLI_FLAG_RSP) != 0) {
		CA_ERR("request failed sanity (%d bytes, checking hdr %zu bytes)\n",
				sz_req, sizeof(*req_hdr));
		if (sz_req >= (int32)sizeof(*req_hdr)) {
			CA_DBG("sz: %d, sizeof(hdr): %zu, mag: 0x%08X, ver: %d, hdr.len: %d, "
					"hdr.fixed_len: %d, hdr.act: %d, hdr.flags: 0x%08x\n",
					sz_req, sizeof(*req_hdr), req_hdr->mag, req_hdr->ver,
					req_hdr->len, req_hdr->fixed_len, req_hdr->act,
					req_hdr->flags);
		}
		return BCME_ERROR;
	}

	CA_DBG("act: %d\n", req_hdr->act);
	*rsp_hdr = *req_hdr;			/* copy header */
	rsp_hdr->flags = CA_CLI_FLAG_RSP;	/* mark response flag */
	rsp_hdr->len = sizeof(*rsp_hdr);	/* reset len to header size till data is appended */
	rem_len = rsp_buf_max - rsp_hdr->len;
	switch (req_hdr->act) {
		case CA_ACT_DEFAULT:
			if (rsp_buf_max < req_hdr->len) {
				CA_ERR("required sz %d > buf sz %d\n", req_hdr->len, rsp_buf_max);
				break;
			}
			data_len = req_hdr->len - req_hdr->fixed_len;
			if (data_len > 0) { /* copy data if any */
				if (data_len > rem_len) {
					CA_ERR("cant copy %d, rem %d\n", data_len, rem_len);
					break;
				}
				memcpy(CA_CLI_DATA(rsp_hdr), CA_CLI_DATA(req_hdr), data_len);
				rsp_hdr->len += data_len;
			}
			*p_sz_rsp = rsp_hdr->len;
			break;
		case CA_ACT_DUMP:
			*p_sz_rsp = rsp_hdr->len; /* place holder; currently handled within cli */
			break;
		case CA_ACT_STATUS:
			rsp_hdr->len += ca_fill_status(cwksp, CA_CLI_DATA(rsp_hdr), rem_len);
			*p_sz_rsp = rsp_hdr->len;
			break;
		case CA_ACT_PAUSE:
			cwksp->flags |= CA_WKSP_FLAG_PAUSE;
			rsp_hdr->len += CA_SNPRINTF_1(CA_CLI_DATA(rsp_hdr), rem_len, "Paused");
			*p_sz_rsp = rsp_hdr->len;
			break;
		case CA_ACT_RESUME:
			cwksp->flags &= ~CA_WKSP_FLAG_PAUSE; /* un-pause */
			rsp_hdr->len += CA_SNPRINTF_1(CA_CLI_DATA(rsp_hdr), rem_len, "Resumed");
			*p_sz_rsp = rsp_hdr->len;
			break;
		case CA_ACT_END:
			cwksp->flags |= CA_WKSP_FLAG_SHUTDOWN;
			rsp_hdr->len += CA_SNPRINTF_1(CA_CLI_DATA(rsp_hdr), rem_len, "Shutting...");
			*p_sz_rsp = rsp_hdr->len;
			break;
		case CA_ACT_FLUSH:
			if ((ret = ca_out_file_flush(cwksp)) == BCME_OK) {
				rsp_hdr->len += CA_SNPRINTF_1(CA_CLI_DATA(rsp_hdr), rem_len,
						"Flushed");
			} else {
				rsp_hdr->len += CA_SNPRINTF_1(CA_CLI_DATA(rsp_hdr), rem_len,
						"Failed to flush (Err:%d)", ret);
			}
			*p_sz_rsp = rsp_hdr->len;
			break;
		default:
			return BCME_ERROR;
	}

	return BCME_OK;
}

/* check for CLI client connecting,
 *	accept connection,
 *		receive command,
 *			process,
 *			respond and
 *		close connection
 */
static int
ca_process_cli_sock(ca_wksp_t *cwksp)
{
	uint32 sz_rsp = 0;
	int32 sz_req = 0;
	int fd = CA_DEFAULT_FD;
	struct sockaddr_in saddr;
	uint len = 0;		/* must be initialized to avoid EINVAL */
	char *req_buf = (char *) cwksp->pkt_cli_req;
	const uint16 req_buf_max = sizeof(cwksp->pkt_cli_req);
	char *rsp_buf = (char *) cwksp->pkt_cli_rsp;
	const uint16 rsp_buf_max = sizeof(cwksp->pkt_cli_rsp);

	if ((fd = accept(cwksp->cli_fd, (struct sockaddr*)&saddr, &len)) < 0) {
		if (errno == EINTR) {
			return BCME_OK;
		} else {
			CA_ERR("cli: socket accept failed: %d/%s\n", errno, strerror(errno));
			return BCME_ERROR;
		}
	}

	/* get command from CLI client */
	if ((sz_req = ca_sread(fd, req_buf, req_buf_max)) < 0) {
		CA_ERR("cli: failed reading from client: %d/%s\n", errno, strerror(errno));
		goto c_done;
	}
	// ca_hexdump_ascii(__FUNCTION__, req_buf, MIN(sz_req, CA_PKT_DUMP_LEN));

	CA_DBG("cli: received %d bytes\n", sz_req);
	if (sz_req >= req_buf_max) {
		CA_ERR("cli: command too large\n");
		goto c_done;
	}

	if (sz_req > 0) {
		ca_process_cli_pkt(cwksp, sz_req, &sz_rsp);
	}

	if (sz_rsp && sz_rsp < rsp_buf_max) {
		CA_DBG("sending cli response: %d bytes\n", sz_rsp);
		if (ca_swrite(fd, rsp_buf, sz_rsp) < 0) {
			CA_ERR("cli: failed to send response: %d/%s\n", errno, strerror(errno));
			goto c_done;
		}
	}

c_done:
	close(fd);
	return errno;
}

/* establish connection to EAPD's cevent sub-module to receive events
 */
int
ca_open_eapd(ca_wksp_t *cwksp)
{
	int reuse = 1;
	struct sockaddr_in saddr = {0};

	if ((cwksp->eapd_fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		CA_ERR("eapd: Unable to open server socket: %d/%s\n", errno, strerror(errno));
		goto e_exit0;
	}
	if (setsockopt(cwksp->eapd_fd, SOL_SOCKET, SO_REUSEADDR,
			(char*)&reuse, sizeof(reuse)) < 0) {
		CA_ERR("eapd: Unable to setsockopt to loopback socket %d.\n", cwksp->eapd_fd);
		goto e_exit1;
	}

	/* bind loopback socket to communicate with EAPD */
	memset(&saddr, 0, sizeof(saddr));
	saddr.sin_family = AF_INET;
	saddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	saddr.sin_port = htons(EAPD_WKSP_CEVENT_UDP_SPORT);
	if (bind(cwksp->eapd_fd, (struct sockaddr *)&saddr, sizeof(saddr)) < 0) {
		CA_ERR("eapd: Unable to bind to socket %d err %d/%s\n", cwksp->eapd_fd,
				errno, strerror(errno));
		goto e_exit1;
	}
	CA_DBG("eapd: opened loopback socket %d\n", cwksp->eapd_fd);
	return BCME_OK;

	/* error handling */
e_exit1:
	close(cwksp->eapd_fd);

e_exit0:
	cwksp->eapd_fd = CA_DEFAULT_FD;
	CA_ERR("eapd: failed to open loopback socket\n");
	return errno;
}

void
ca_close_eapd(ca_wksp_t *cwksp)
{
	CA_DBG("eapd: closing loopback socket %d\n", cwksp->eapd_fd);

	/* clsoe eapd socket */
	if (cwksp->eapd_fd != CA_DEFAULT_FD) {
		close(cwksp->eapd_fd);
		cwksp->eapd_fd = CA_DEFAULT_FD;
		CA_DBG("eapd: closed loopback socket\n");
	}
	return;
}

/* transmit cevent control message through the socket */
int
ca_eapd_send_pkt(ca_wksp_t *cwksp, struct iovec *frags, int nfrags)
{
	struct msghdr mh;
	struct sockaddr_in to;
	struct iovec *iov;
	int i, rc = 0;

	if (!nfrags)
		return -1;
	assert(frags != NULL);

	if (frags->iov_len < sizeof(struct ether_header)) {
		return -1;
	}

	/* allocate iov buffer */
	iov = malloc(sizeof(struct iovec) * (nfrags + 1));
	if (iov == NULL) {
		CA_ERR("eapd : failed to allocate memory for iov\n");
		return -1;
	}

	to.sin_addr.s_addr = inet_addr(EAPD_WKSP_UDP_ADDR);
	to.sin_family = AF_INET;
	to.sin_port = htons(EAPD_WKSP_CEVENT_UDP_RPORT);

	iov[0].iov_base = (void *)cwksp->interface;
	iov[0].iov_len = IFNAMSIZ;

	for (i = 1; i <= nfrags; i++) {
		iov[i].iov_base = frags[i-1].iov_base;
		iov[i].iov_len = frags[i-1].iov_len;
	}

	memset(&mh, 0, sizeof(mh));
	mh.msg_name = (void *)&to;
	mh.msg_namelen = sizeof(to);
	mh.msg_iov = iov;
	mh.msg_iovlen = nfrags + 1;

	if (sendmsg(cwksp->eapd_fd, &mh, 0) < 0) {
		rc = errno;
	}

	free(iov);
	return rc;
}

static int
ca_identify_wps_msg_type(uint8 wps_msg_type, char* pheader, size_t hsz)
{
	int len = 0;

	switch (wps_msg_type) {
		case CA_WPS_ID_MESSAGE_M1:
			CA_DBG("CA_WPS_ID_MESSAGE_M1");
			len = ca_snprintf(pheader, hsz, "_WPS_M1");
			break;
		case CA_WPS_ID_MESSAGE_M2:
			CA_DBG("CA_WPS_ID_MESSAGE_M2");
			len = ca_snprintf(pheader, hsz, "_WPS_M2");
			break;
		case CA_WPS_ID_MESSAGE_M2D:
			CA_DBG("CA_WPS_ID_MESSAGE_M2D");
			len = ca_snprintf(pheader, hsz, "_WPS_M2D");
			break;
		case CA_WPS_ID_MESSAGE_M3:
			CA_DBG("CA_WPS_ID_MESSAGE_M3");
			len = ca_snprintf(pheader, hsz, "_WPS_M3");
			break;
		case CA_WPS_ID_MESSAGE_M4:
			CA_DBG("CA_WPS_ID_MESSAGE_M4");
			len = ca_snprintf(pheader, hsz, "_WPS_M4");
			break;
		case CA_WPS_ID_MESSAGE_M5:
			CA_DBG("CA_WPS_ID_MESSAGE_M5");
			len = ca_snprintf(pheader, hsz, "_WPS_M5");
			break;
		case CA_WPS_ID_MESSAGE_M6:
			CA_DBG("CA_WPS_ID_MESSAGE_M6");
			len = ca_snprintf(pheader, hsz, "_WPS_M6");
			break;
		case CA_WPS_ID_MESSAGE_M7:
			CA_DBG("CA_WPS_ID_MESSAGE_M7");
			len = ca_snprintf(pheader, hsz, "_WPS_M7");
			break;
		case CA_WPS_ID_MESSAGE_M8:
			CA_DBG("CA_WPS_ID_MESSAGE_M8");
			len = ca_snprintf(pheader, hsz, "_WPS_M8");
			break;
		case CA_WPS_ID_MESSAGE_ACK:
			CA_DBG("CA_WPS_ID_MESSAGE_ACK");
			len = ca_snprintf(pheader, hsz, "_WPS_ACK");
			break;
		case CA_WPS_ID_MESSAGE_NACK:
			CA_DBG("CA_WPS_ID_MESSAGE_NACK");
			len = ca_snprintf(pheader, hsz, "_WPS_NACK");
			break;
		case CA_WPS_ID_MESSAGE_DONE:
			CA_DBG("CA_WPS_ID_MESSAGE_DONE");
			len = ca_snprintf(pheader, hsz, "_WSC_DONE");
			break;
		default:
			CA_DBG("Default: wps_msg_type %u\n", wps_msg_type);
			break;
	}

	return len;
}

static void
ca_identify_eap_type(ca_wksp_t *cwksp, wl_cevent_t *ce, eapol_header_t *eapol,
		char *pheader, size_t hsz)
{
	char *direction = (ce->type == CEVENT_TYPE_A2D ? "TX" : "RX");
	eap_header_t *eap = (eap_header_t *) eapol->body;
	int len = 0;

	switch (eap->type) {
		case EAP_IDENTITY:
			CA_DBG("EAP_IDENTITY\n");
			len += ca_snprintf(pheader + len, (hsz - len), "_ID_%s", direction);
			break;
		case EAP_NOTIFICATION:
			CA_DBG("EAP_NOTIFICATION\n");
			break;
		case EAP_NAK:
			CA_DBG("EAP_NAK\n");
			break;
		case EAP_MD5:
			CA_DBG("EAP_MD5\n");
			break;
		case EAP_OTP:
			CA_DBG("EAP_OTP\n");
			break;
		case EAP_GTC:
			CA_DBG("EAP_GTC\n");
			break;
		case EAP_TLS:
			CA_DBG("EAP_TLS\n");
			break;
		case EAP_EXPANDED:
			CA_DBG("EAP_EXPANDED\n");

			ca_wps_eap_hdr *ca_wps = (ca_wps_eap_hdr *)((char *)eapol->body);
			uint8 *wps_msg = NULL;
			uint8 wps_msg_type = 0;
			uint8 opcode = ca_wps->opcode;

			CA_DBG("opcode %u\n", opcode);

			if (opcode == CA_WSC_START) {
				snprintf(pheader, hsz, "_WSC_START_%s", direction);
			} else if (opcode == CA_WSC_ACK) {
				snprintf(pheader, hsz, "_WSC_ACK_%s", direction);
			} else if (opcode == CA_WSC_NACK) {
				snprintf(pheader, hsz, "_WSC_NACK_%s", direction);
			} else if (opcode == CA_WSC_MSG) {
				wps_msg =  (uint8 *)(ca_wps + 1);
				wps_msg_type = *(wps_msg + CA_WPS_MSGTYPE_OFFSET);
				CA_DBG("wps msg type %u\n", wps_msg_type);
				len = ca_identify_wps_msg_type(wps_msg_type, pheader, hsz);
				ca_snprintf(pheader + len, (hsz - len), "_%s", direction);
			} else if (opcode == CA_WSC_DONE) {
				snprintf(pheader, hsz, "_WSC_DONE_%s", direction);
			} else if (opcode == CA_WSC_FRAG_ACK) {
				snprintf(pheader, hsz, "_WSC_FRAG_ACK_%s", direction);
			} else {
				CA_DBG("Unhandled: opcode %u\n", opcode);
			}
			break;
		default: CA_DBG("Default: eap->type %u \n", eap->type);
			 break;
	} /* switch */

}

static int
ca_identify_eap_code(ca_wksp_t *cwksp, wl_cevent_t *ce,
		eapol_header_t *eapol, char *pheader, size_t hsz)
{
	eap_header_t *eap = (eap_header_t *) eapol->body;
	uint8 eap_code = eap->code;
	uint16 eapol_length = ntohs(eapol->length);
	char *direction = (ce->type == CEVENT_TYPE_A2D ? "TX" : "RX");
	int rc = BCME_OK;
	int len = 0;

	CA_DBG("EAP: code: %s/%u,  id %u, len %u\n", CA_EAP_CODE2STR(eap_code),
			eap_code, eap->id, ntohs(eap->length));

	if ((eap_code == EAP_REQUEST) || (eap_code == EAP_RESPONSE)) {
		len = ca_snprintf(pheader, hsz, CA_EAP_CODE2STR(eap_code));
		ca_identify_eap_type(cwksp, ce, eapol, (pheader + len), (hsz - len));
	} else if (eapol_length == EAP_HEADER_LEN &&
			(eap_code == EAP_SUCCESS || eap_code == EAP_FAILURE)) {
			snprintf(pheader, hsz, "%s_%s", CA_EAP_CODE2STR(eap_code), direction);
	} else {
		CA_DBG("Unknown eap_code %u\n", eap_code);
		rc = BCME_ERROR;
	}

	return rc;
}

/**
 *  For distinguishing M2/M4 in cevent without state information based on key info & data length.
 *  1) key_info & WPA_KEY_MIC:
 *     - Both M2 and M4 will have MIC.
 *  2) key_info & WPA_KEY_SECURE
 *     - M2 may or may not be be secure depending on rekey/PMKSA.
 *     - M4 will always be secure.
 *  3) key_data_len
 *     - Both M2 and M4 may have key data of variable lengths.
 *     - But key data of M4 is typically either
 *       -- 0 octets long (empty) in WPA2 or
 *       -- 12 octets long (for MAC addr KDE) in WPA3/ML cases.
 *
 *  Rarely, in M2 as well, RSNE in key data may be of 12 octets.
 *  Those may be mis-identified as M4 by our logic in rekey (where key_info has WPA_KEY_SECURE too).
 *  Without holding states per association per client, this is the best possible within cevent.
 *
 *  Ref: IEEE 802.11 REVme D7.0 : 12.7.2 EAPOL-Key frames
 */
#define CE_M4_KEY_DATA_ALT_LEN (12)

static int
ca_identify_eapol_keys(ca_wksp_t *cwksp, wl_cevent_t *ce,
		eapol_header_t *eapol, char *pheader, size_t hsz)
{
	uint8 key_type;
	eapol_wpa_key_header_t *eapol_key = NULL;	/* WPA/802.11i/WPA2 EAPOL key */
	uint16 key_info, key_len, key_data_len;
	char *direction = (ce->type == CEVENT_TYPE_A2D ? "TX" : "RX");

	eapol_key = (eapol_wpa_key_header_t *)eapol->body; /* EAPOL-Key */

	key_type = (eapol_key->type);
	key_info = ntohs(eapol_key->key_info);
	key_len = ntohs(eapol_key->key_len);
	key_data_len = ntohs(eapol_key->data_len);

	CA_DBG("EAPOL-key: type %d info 0x%04x, len %d data_len: %d\n",
			key_type, key_info, key_len, key_data_len);

	if (key_info & WPA_KEY_REQ) {
		CA_DBG("Key Request\n");
		if (key_info & WPA_KEY_ERROR) {
			CA_DBG("Key Request Error\n");
			snprintf(pheader, hsz, "Key-Req-Err");
			return BCME_OK;
		}
	} else if (key_info & WPA_KEY_PAIRWISE) {
		uint16 value = key_info & (WPA_KEY_INSTALL | WPA_KEY_ACK | WPA_KEY_MIC);
		CA_DBG("Key Pairwise, install|ack|mic:%d\n", value);
		switch (value) {
			case WPA_KEY_ACK:
				CA_DBG("WPA Key Ack\n");
				snprintf(pheader, hsz, "M1_%s", direction);
				return BCME_OK;
			case WPA_KEY_MIC:
				/* M4 has MIC, is secure and typically has 0 or 12 octet KDE */
				if ((key_info & WPA_KEY_SECURE) != 0 && (!key_data_len ||
					key_data_len == CE_M4_KEY_DATA_ALT_LEN)) {
					CA_DBG("WPA Key MIC, SECURE and %u byte key data - M4\n",
							key_data_len);
					snprintf(pheader, hsz, "M4_%s", direction);
				} else {
					CA_DBG("WPA Key MIC and has key data - M2\n");
					snprintf(pheader, hsz, "M2_%s", direction);
				}
				return BCME_OK;
			case (WPA_KEY_INSTALL | WPA_KEY_ACK | WPA_KEY_MIC):
				CA_DBG("WPA Key MIC - M3\n");
				snprintf(pheader, hsz, "M3_%s", direction);
				return BCME_OK;
			default:
				CA_MSG("Default case.\n");
				return BCME_UNSUPPORTED;
		}
	} else {
		if (key_info & WPA_KEY_ACK) {
			CA_DBG("Neither Req nor Pairwise. Has WPA Key Ack - G1\n");
			snprintf(pheader, hsz, "G1_%s", direction);
		} else {
			CA_DBG("Neither Req nor Pairwise. No WPA Key Ack - G2\n");
			snprintf(pheader, hsz, "G2_%s", direction);
		}
		return BCME_OK;
	}

	return BCME_UNSUPPORTED;

}

static int
ca_identify_eapol(ca_wksp_t *cwksp, wl_cevent_t *ce,
		eapol_header_t *eapol, char *pheader, size_t hsz)
{
	int rc = BCME_OK;
	char *direction = (ce->type == CEVENT_TYPE_A2D ? "TX" : "RX");

	CA_DBG("ce_ts %llums, eapol_ver %d, eapol_type %d, eapol_len %d\n",
			ce->timestamp, eapol->version, eapol->type, ntohs(eapol->length));

	switch (eapol->type) {
		case EAP_PACKET:
			CA_DBG("EAP_PACKET\n");
			rc = ca_identify_eap_code(cwksp, ce, eapol, pheader, hsz);
			break;
		case EAPOL_START:
			CA_DBG("EAPOL_START\n");
			snprintf(pheader, hsz, "EAPOL_START_%s", direction);
			break;
		case EAPOL_LOGOFF:
			CA_DBG("EAPOL_LOGOFF\n");
			break;
		case EAPOL_KEY:
			CA_DBG("EAPOL_KEY\n");
			rc = ca_identify_eapol_keys(cwksp, ce, eapol, pheader, hsz);
			break;
		case EAPOL_ASF:
			CA_DBG("EAPOL_ASF\n");
			break;
		default:
			CA_DBG("Default\n");
			break;
	}

	return rc;

}

/* Handle events from driver to application(s) or
 * frames(ex: EAPOL) from application to driver.
 */
static int
ca_identify_a2d_d2a(ca_wksp_t *cwksp, wl_cevent_t  *ce, char *pheader, size_t hsz,
		char *pat, size_t asz)
{
	struct ether_header *ce_eth = NULL;
	uint16 ce_eth_type;
	eapol_header_t *ce_eapol = NULL;

	CA_DBG("Checking for a2d d2a\n");
	snprintf(pat, asz, "EAPD");

	if (CE_HAS_ETH_HDR((ce->flags))) {
		CA_DBG("cevent has encapsulated frame header in data\n");
		/* Ethernet header present. Decapsulate. */
		ce_eth = (struct ether_header *)(ce->data);
		ce_eth_type = ntohs(ce_eth->ether_type);

		CA_DBG("ce ether type %d\n", ce_eth_type);

		if (CA_IS_EAPOL_OR_PREAUTH(ce_eth_type)) {
			ce_eapol = (eapol_header_t *)(ce_eth);
			CA_DBG("EAPOL or PREAUTH frame\n");
			return ca_identify_eapol(cwksp, ce, ce_eapol, pheader, hsz);
		} else {
			CA_MSG("NOT EAPOL or PREAUTH(unhandled)\n");
			if (ca_d_verbose == CA_VERBOSE_DBG && ce->length >= sizeof(*ce)) {
				ca_hexdump_ascii(__FUNCTION__, (uint8 *)ce,
						MIN(ce->length, CA_PKT_DUMP_LEN));
			}
		}
	} else {
		CA_MSG("No encapsulated frame header in cevent data\n");
		if (ca_d_verbose == CA_VERBOSE_DBG && ce->length >= sizeof(*ce)) {
				ca_hexdump_ascii(__FUNCTION__, (uint8 *)ce,
						MIN(ce->length, CA_PKT_DUMP_LEN));
		}
	}

	return BCME_UNSUPPORTED;
}

static int
ca_identify_a2c(ca_wksp_t *cwksp, wl_cevent_t *ce, uint32 reason, char *pheader, size_t hsz)
{
	CA_DBG("Checking for a2c by ce msgtype %u\n", ce->msgtype);
	switch (ce->msgtype)  {
		case CEVENT_A2C_MT_PTK_INSTALL:
			CA_MSG("PTK installation\n");
			snprintf(pheader, hsz, "PTK_INSTALL");
			return BCME_OK;
		case CEVENT_A2C_MT_GTK_INSTALL:
			CA_MSG("GTK installation\n");
			snprintf(pheader, hsz, "GTK_INSTALL");
			return BCME_OK;
		case CEVENT_A2C_MT_ACS_CH_SW:
			{
				char ch_str[CHANSPEC_STR_LEN] = {0};
				const char *acs_trig[] = {
					"INIT", "IOCTL", "CHANIM", "TIMER",
					"CISCAN", "TXOP", "NONACS", "DFS-REENTRY", "TXFAIL", "ZDFS"
				};
				if (CEVENT_DATA_LEN(ce) >= sizeof(chanspec_t)) {
					wf_chspec_ntoa(*((chanspec_t*)CEVENT_DATA(ce)), ch_str);
				}
				CA_MSG("Channel_Switch_Reason\n");
				ca_snprintf(pheader, hsz, "ACS_%s(%s)",
					((reason < ARRAY_SIZE(acs_trig)) ? acs_trig[reason] :
					 "UNKNOWN"), ch_str);
				return BCME_OK;
			}
		default:
			CA_MSG("Default. ce msgtype: %u\n", ce->msgtype);
			return BCME_UNSUPPORTED;
	}
}

/** the following info needs to be encoded in the 'flag' bits:
 * "(bssidx:0), mod:WLC, stall_Type:ONCE"
 *
 * Nibble 1: Bit 0-3: STALL module:
 *	Bit0: wlc/global level
 *	Bit1: BSS level
 *	Bit2: SCB level
 *
 * Nibble 2: Bit 4-7: Stall type:
 *	Bit 4: ONCE stall.
 *	Bit 5: PROLONG stall.
 *
 * Nibble 3:Bit 8-11: bssidx number.
 *
 */

#define CE_STS_HC_DSTALL_MODULE_MASK		0x0F
#define CE_STS_HC_DSTALL_MODULE_GLOBAL		0x00
#define CE_STS_HC_DSTALL_MODULE_BSS		0x01
#define CE_STS_HC_DSTALL_MODULE_SCB		0x02

#define CE_STS_HC_DSTALL_TYPE_MASK		0xF0
#define CE_STS_HC_DSTALL_TYPE_ONCE		0x04
#define CE_STS_HC_DSTALL_TYPE_PROLONG		0x05

#define CE_STS_HC_DSTALL_BSS_IDX_MASK		0xF00
#define CE_STS_HC_DSTALL_BSS_IDX_BIT		8

#define CE_STS_HC_DSTALL_LAST_PKTDROP_MASK	0xFF000
#define CE_STS_HC_DSTALL_LAST_PKTDROP_SHIFT	(12)

/** Utility function to set the bit for hc dstall module */
static void ca_hc_stall_module_bitset(char stall_module, uint32 *flags)
{
	uint8 bitpos = 0;

	switch (stall_module)
	{
		case WLC_DSTALL_MODULE_GLOBAL:
			bitpos = CE_STS_HC_DSTALL_MODULE_GLOBAL;
			break;
		case WLC_DSTALL_MODULE_BSSCFG:
			bitpos = CE_STS_HC_DSTALL_MODULE_BSS;
			break;
		case WLC_DSTALL_MODULE_SCB:
			bitpos = CE_STS_HC_DSTALL_MODULE_SCB;
			break;
	}
	*flags |= (CE_STS_HC_DSTALL_MODULE_MASK & (1 << bitpos));
}

/** Utility function to set the bit for hc dstall type */
static void ca_hc_stall_type_bitset(char stall_type, uint32 *flags)
{
	uint8 bitpos = 0;

	switch (stall_type)
	{
		case WLC_DSTALL_ONCE:
			bitpos = CE_STS_HC_DSTALL_TYPE_ONCE;
			break;
		case WLC_DSTALL_PROLONG:
			bitpos = CE_STS_HC_DSTALL_TYPE_PROLONG;
			break;
	}
	*flags |= (CE_STS_HC_DSTALL_TYPE_MASK & (1 << bitpos));
}

/* Parse and log the debug data for data stall health check */
static void
ca_handle_hc_stall_debug_data(uint8 *p, uint16 unit, uint32 *flags)
{
	wl_dstall_hc_info_cev_t *hc_info = (wl_dstall_hc_info_cev_t *)p;
	wl_dstall_hc_log_t *hc_log = NULL;

	hc_log = &(hc_info->dstall_log);

	ca_hc_stall_module_bitset(hc_log->stall_module, flags);
	ca_hc_stall_type_bitset(hc_log->stall_type, flags);
	*flags |= (CE_STS_HC_DSTALL_BSS_IDX_MASK &
			(hc_log->bssidx << CE_STS_HC_DSTALL_BSS_IDX_BIT));
	*flags |= (CE_STS_HC_DSTALL_LAST_PKTDROP_MASK &
			(hc_info->last_pktdrop_rsn << CE_STS_HC_DSTALL_LAST_PKTDROP_SHIFT));
}

static void
ca_handle_healthcheck_debug_data(wl_cevent_t *ce,
		char *pheader, size_t hsz, uint32 *flags)
{
	uint8 *p = NULL;
	char header[BUFSZ];
	bcm_alertind_t *alertind_ptr = NULL;
	bcm_event_healthcheck_t *dngl_hc = NULL;
	uint16 tag = 0;
	uint16 taglen = 0;
	uint16 top_module_tag = 0xFF;
	uint8 unit;

	/* Parse the hc event */
	alertind_ptr = (bcm_alertind_t *)ce->data;
	if (CEVENT_DATA_LEN(ce) < OFFSETOF(bcm_alertind_t, value))
		return;
	tag = alertind_ptr->tag;
	taglen = alertind_ptr->length;
	p = (uint8 *)alertind_ptr->value;
	CA_DBG("HC event Tag:0x%x, Len:%d\n", tag, taglen);

	switch (tag) {
		case ALERT_IND_TAG_HEALTH_CHECK_TRAP:
			/* fall through */
		case ALERT_IND_TAG_HEALTH_CHECK_ERR:
			dngl_hc = (bcm_event_healthcheck_t *)p;
			unit = ((0xFF00 & dngl_hc->top_module_tag) >> 8);
			top_module_tag = 0x00FF & (dngl_hc->top_module_tag);
			CA_DBG("wl%d: HC sub Tag:0x%x, Len:%d\n", unit,
				top_module_tag, dngl_hc->top_module_len);
			p = (uint8 *)dngl_hc->value;
			snprintf(header, hsz,
					"HC '%s'\t",
					wlc_hc_module_name[top_module_tag]);
			memcpy(pheader, header, strlen(header)+1);
			switch (top_module_tag) {
				case WL_HC_DD_RX_STALL:
					/* fall through */
				case WL_HC_DD_TX_STALL:
					ca_handle_hc_stall_debug_data(p, unit, flags);
					break;
				default:
					break;
			}
			break;
	}
}

static int
ca_identify_d2c_reason(ca_wksp_t *cwksp, wl_cevent_t *ce, uint32 reason,
	char *pheader, size_t hsz, uint32 *flags)
{
	int ret = BCME_UNSUPPORTED;
	CA_DBG("Checking for d2c by ce msgtype %u\n", ce->msgtype);
	switch (ce->msgtype)  {
		case CEVENT_D2C_MT_BTM_REQ:
			CA_MSG("ce msgtype: %u\n", ce->msgtype);
			break;
		case CEVENT_D2C_MT_BTM_RESP:
			if (reason < CEVENT_BTM_RESP_REASON_LAST) {
				CA_DBG("%s\n", ca_btm_resp_str[reason]);
				snprintf(pheader, hsz, "%s", ca_btm_resp_str[reason]);
				return BCME_OK;
			}
			break;
		case CEVENT_D2C_MT_BTM_QUERY:
			CA_MSG("ce msgtype: %u\n", ce->msgtype);
			break;
		case CEVENT_D2C_MT_HC:
			ca_handle_healthcheck_debug_data(ce, pheader, hsz, flags);
			ret = BCME_OK;
			break;
		default:
			CA_MSG("Default. ce msgtype: %u\n", ce->msgtype);
	}

	return ret;
}

static int
ca_identify_bcm_event(ca_wksp_t *cwksp, uint32 be_event_type, char *pheader, size_t hsz)
{
	if (be_event_type < ARRAY_SIZE(ca_bcm_event_str)) {
		CA_DBG("%s/%d\n", ca_bcm_event_str[be_event_type], be_event_type);
		snprintf(pheader, hsz, "%s/%d", ca_bcm_event_str[be_event_type], be_event_type);
		return BCME_OK;
	} else {
		CA_DBG("Unknown event %d\n", be_event_type);
		snprintf(pheader, hsz, "E-Unknown/%d", be_event_type);
		return BCME_UNSUPPORTED;
	}
}

static int
ca_identify_prune(ca_wksp_t *cwksp, uint32 reason, char *pheader, size_t hsz)
{
	if (reason && reason < ARRAY_SIZE(ca_prune_str)) {
		CA_DBG("%s\n", ca_prune_str[reason]);
		snprintf(pheader, hsz, "%s", ca_prune_str[reason]);
		return BCME_OK;
	} else {
		CA_DBG("Unknown prune reason %d\n", reason);
		return BCME_UNSUPPORTED;
	}
}

static void
ca_pktlog_add_pcap_rec(pktlog_node_t *pktlog_data, int datalen, uint64 ca_ts)
{
	pktlog_data->pcap_rec_h.ts_sec = ca_ts/1000;
	pktlog_data->pcap_rec_h.ts_usec = (ca_ts % 1000) * 1000;
	pktlog_data->pcap_rec_h.incl_len = datalen;
	pktlog_data->pcap_rec_h.orig_len = datalen;
}

static int
get_interface_value(char *ifname)
{
	char *if_ptr = NULL;

	if (ifname == NULL) {
		CA_DBG("ifname is null return -1\n");
		return -1;
	}
	if_ptr = strstr(ifname, "wl");
	if (if_ptr != NULL) {
		return (int)strtol(&if_ptr[2], NULL, 10);
	}
	return -1;
}

static int
ca_process_pktlog(ca_wksp_t *cwksp, void *data, int datalen, uint64 ca_ts)
{
	pktlog_node_t *pktlog_data = NULL;
	bcm_event_t *be = (bcm_event_t *)(cwksp->pkt_eapd);
	wl_event_msg_t * be_event;
	char ifname[IFNAMSIZ+1] = {0,};
	int if_val = 0;

	if (cwksp->pcap_array == NULL) {
		return BCME_ERROR;
	}
	pktlog_data =
		(pktlog_node_t *)malloc(sizeof(pktlog_node_t));
	if (pktlog_data == NULL) {
		CA_DBG("Can't alloc pktlog_data \n");
		return BCME_ERROR;
	}

	pktlog_data->data = malloc(datalen);
	if (pktlog_data->data == NULL) {
		free(pktlog_data);
		CA_DBG("Can't alloc pktlog_data->data \n");
		return BCME_ERROR;
	}

	be_event = (wl_event_msg_t *) (&(be->event));
	strlcpy(ifname, be_event->ifname, sizeof(be_event->ifname));

	ca_pktlog_add_pcap_rec(pktlog_data, datalen, ca_ts);

	/* Extract the # from "wl#" (within 'ifname')
	 * and use that index. It is assumed that they will correspond
	 */
	if_val = get_interface_value((char*)ifname);
	if (if_val >= 0) {
		cwksp->pcap_array[if_val].pktlog_out_size += sizeof(ca_pktlog_pcap_rec_hdr_t);
	} else {
		CA_DBG("no interface pktlog process for header\n");
		if (pktlog_data->data) {
			free(pktlog_data->data);
		}
		if (pktlog_data) {
			free(pktlog_data);
		}
		return BCME_ERROR;
	}

	memcpy(pktlog_data->data, data, datalen);
	if (ca_d_verbose == CA_VERBOSE_DBG) {
		ca_hexdump_ascii("pktlog_data", (uint8 *)pktlog_data->data, 32);
	}

	dll_append(&cwksp->pktlog_h, &pktlog_data->pktlog_list_p);
	cwksp->pcap_array[if_val].pktlog_out_size += datalen;
	CA_DBG("wl%d : cwksp->totol_pktlog_out_size : %d\n",
		if_val, cwksp->pcap_array[if_val].pktlog_out_size);

	return BCME_OK;
}

void
ca_pktlog_add_pcap_header(ca_wksp_t *cwksp, char *ifname)
{
	int if_val = 0;
	/* adding wire shark pcap header */
	ca_pktlog_pcap_hdr_t pcap_h;
	pcap_h.magic_number = PKTLOG_PCAP_MAGIC_NUM;
	pcap_h.version_major = PKTLOG_PCAP_MAJOR_VER;
	pcap_h.version_minor = PKTLOG_PCAP_MINOR_VER;
	pcap_h.thiszone = 0;
	pcap_h.sigfigs = 0;
	pcap_h.snaplen = PKTLOG_PCAP_SNAP_LEN;
	pcap_h.network = PKTLOG_PCAP_RADIOTAP_NETWORK_TYPE;

	if (cwksp->pcap_array == NULL) {
		CA_DBG("Pcap Header Write Error, pcap_array is NULL\n");
		return;
	}
	/* write the pcap header to every .pcap file */
	if (strncmp(ifname, "all", strlen("all")) == 0) {
		for (uint32 i = 0; i < cwksp->pcap_files; ++i) {
			if (cwksp->pcap_array[i].pktlog_out) {
				fwrite(&pcap_h, sizeof(pcap_h), 1, cwksp->pcap_array[i].pktlog_out);
				fflush(cwksp->pcap_array[i].pktlog_out);
				cwksp->pcap_array[i].pktlog_out_size +=
					sizeof(ca_pktlog_pcap_hdr_t);
				cwksp->pcap_array[i].pktlog_dump_s +=
					sizeof(ca_pktlog_pcap_hdr_t);
			}
		}
	} else {
		if_val = get_interface_value(ifname);
		if (if_val >= 0 && cwksp->pcap_array[if_val].pktlog_out) {
			fwrite(&pcap_h, sizeof(pcap_h), 1, cwksp->pcap_array[if_val].pktlog_out);
			fflush(cwksp->pcap_array[if_val].pktlog_out);
			cwksp->pcap_array[if_val].pktlog_out_size += sizeof(ca_pktlog_pcap_hdr_t);
		}
	}
}

void
ca_pktlog_init(ca_wksp_t *cwksp)
{
	/* init pktlog list */
	dll_init(&cwksp->pktlog_h);
	cwksp->pcap_array = NULL;
	cwksp->pcap_files = 0;
	cwksp->pktlog_dump_triggered = 0;
	cwksp->pktlog_dump_ts = ca_get_curr_time();

	/* init output file */
	ca_config_pktlog_init_out_file(cwksp, "ceventd_pktlog_out");
	/* add pcap header */
	ca_pktlog_add_pcap_header(cwksp, "all");
}

void
ca_pktlog_reinit(ca_wksp_t *cwksp, char *ifname)
{
	dll_t *elem_p, *next_p;
	pktlog_node_t *pktdata;
	int if_val = 0;

	/* remove all pktlog list */
	for (elem_p = dll_head_p(&cwksp->pktlog_h);
		!dll_end(&cwksp->pktlog_h, elem_p); elem_p = next_p) {
		next_p = dll_next_p(elem_p);

		pktdata = (pktlog_node_t *)elem_p;
		free(pktdata->data);
		dll_delete(elem_p);
		free(pktdata);
	}

	/* close file */
	if_val = get_interface_value(ifname);
	if (if_val >= 0 && cwksp->pcap_array && cwksp->pcap_array[if_val].pktlog_out) {
		fclose(cwksp->pcap_array[if_val].pktlog_out);
		cwksp->pcap_array[if_val].pktlog_out = NULL;

		CA_DBG("change current file into back up file\n");
		ca_snprintf(cwksp->pktlog_out_path, sizeof(cwksp->pktlog_out_path),
			"/tmp/%s_ce_pktlog.pcap", ifname);
		ca_snprintf(cwksp->pktlog_out_bak_path, sizeof(cwksp->pktlog_out_bak_path),
			"/tmp/%s_ce_pktlog_bak.pcap", ifname);

		if (rename(cwksp->pktlog_out_path, cwksp->pktlog_out_bak_path) < 0) {
			CA_DBG("failed to rename current file '%s' to back up file '%s'\n",
				cwksp->pktlog_out_path, cwksp->pktlog_out_bak_path);
		}

		cwksp->pcap_array[if_val].pktlog_out = fopen(cwksp->pktlog_out_path, "wb");
		cwksp->pcap_array[if_val].pktlog_out_size = 0;
		cwksp->pcap_array[if_val].pktlog_dump_s = 0;
	}

	CA_DBG("change current file into back up file : interface %s\n", ifname);

	dll_init(&cwksp->pktlog_h);

	/* add pcap header */
	if (if_val >= 0 && cwksp->pcap_array && cwksp->pcap_array[if_val].pktlog_out) {
		ca_pktlog_add_pcap_header(cwksp, ifname);
	}
}

void
ca_pktlog_deinit(ca_wksp_t *cwksp)
{
	dll_t *elem_p, *next_p;
	pktlog_node_t *pktdata;

	/* remove all pktlog list */
	for (elem_p = dll_head_p(&cwksp->pktlog_h);
		!dll_end(&cwksp->pktlog_h, elem_p); elem_p = next_p) {
		next_p = dll_next_p(elem_p);

		pktdata = (pktlog_node_t *)elem_p;
		free(pktdata->data);
		dll_delete(elem_p);
		free(pktdata);
	}

	for (uint32 i = 0; i < cwksp->pcap_files; ++i) {
		if (cwksp->pcap_array) {
			cwksp->pcap_array[i].pktlog_out_size = 0;
			if (cwksp->pcap_array[i].pktlog_out) {
				fclose(cwksp->pcap_array[i].pktlog_out);
				cwksp->pcap_array[i].pktlog_out = NULL;
			}
		}
	}
	if (cwksp->pcap_array) {
		free(cwksp->pcap_array);
	}
}

void
ca_write_pktlog(ca_wksp_t *cwksp, char* ifname)
{
	dll_t *elem_p, *next_p;
	pktlog_node_t *pktdata;
	uint32 cur_size = 0;
	uint32 datalen = 0;
	int if_val = 0;
	radiotap_dummy_t rtdummy;

	if_val = get_interface_value(ifname);
	if (if_val >= 0 && cwksp->pcap_array) {
		if (cwksp->pcap_array[if_val].pktlog_out_size ==
			cwksp->pcap_array[if_val].pktlog_dump_s) {
			return;
		}
	}

	/* all pktlog list */
	for (elem_p = dll_head_p(&cwksp->pktlog_h);
		!dll_end(&cwksp->pktlog_h, elem_p); elem_p = next_p) {
		next_p = dll_next_p(elem_p);

		pktdata = (pktlog_node_t *)elem_p;
		datalen = pktdata->pcap_rec_h.incl_len;

		if_val = get_interface_value(ifname);
		if (if_val >= 0 && cwksp->pcap_array) {
			bzero(&rtdummy, sizeof(radiotap_dummy_t));
			rtdummy.it_len = (uint16)HTOL16(sizeof(radiotap_dummy_t));
			rtdummy.it_present = HTOL32(DEFAULT_RADIOTAP_PRESENT_FLAG);
			pktdata->pcap_rec_h.incl_len += rtdummy.it_len;
			pktdata->pcap_rec_h.orig_len += rtdummy.it_len;

			/* write pcap record header */
			fwrite(&pktdata->pcap_rec_h, sizeof(ca_pktlog_pcap_rec_hdr_t),
				1, cwksp->pcap_array[if_val].pktlog_out);
			cur_size += sizeof(ca_pktlog_pcap_rec_hdr_t);

			/* write radio tap dummy */
			fwrite(&rtdummy, rtdummy.it_len, 1, cwksp->pcap_array[if_val].pktlog_out);
			cur_size += sizeof(radiotap_dummy_t);

			/* write data */
			fwrite(pktdata->data, datalen, 1, cwksp->pcap_array[if_val].pktlog_out);
			fflush(cwksp->pcap_array[if_val].pktlog_out);

	                cur_size += datalen;
	                cwksp->pcap_array[if_val].pktlog_dump_s += cur_size;
		} else {
			CA_DBG("no interface pktlog process for data\n");
		}

		free(pktdata->data);
		dll_delete(elem_p);
		free(pktdata);
	}
}

#define IS_PKTLOG_PKT(ce)	((ce->type == CEVENT_TYPE_D2C) &&		\
	(((ce->msgtype >=  CEVENT_D2C_MT_AUTH_TX) && (ce->msgtype < CEVENT_D2C_MT_TX_LAST)) || \
	 ((ce->msgtype >= CEVENT_D2C_MT_AUTH_RX) && (ce->msgtype < CEVENT_D2C_MT_RX_LAST)) || \
	 ((ce->msgtype >= CEVENT_D2C_MT_ARP_TX) && (ce->msgtype < CEVENT_D2C_MT_HC))))

#define IS_ARP_PKT(ce)		((ce->type == CEVENT_TYPE_D2C) &&	\
	((ce->msgtype == CEVENT_D2C_MT_ARP_TX) || (ce->msgtype == CEVENT_D2C_MT_ARP_RX)))

/* Process the dual encapsulated data received from cevnt sub-module of eapd layer.
 * Data received here is a brcmevent containing a cevent which futher contains the
 * actual data tapped at eapd by cevent sub-module. We need to handle the actual data
 * that is pointed to by cevent->data.
 */
static int
ca_process_eapd_pkt(ca_wksp_t *cwksp, int bytes, uint64 ca_ts)
{
	bcm_event_t *be = (bcm_event_t *)(cwksp->pkt_eapd);
	wl_cevent_t *ce =  (wl_cevent_t *)(be + 1);
	char header[BUFSZ] = "Generic";
	const size_t hsz = sizeof(header);
	char at[BUFSZ] = "DRIVER";
	char dir[BUFSZ] = "--";
	const size_t asz = sizeof(at);
	uint8 ifname[IFNAMSIZ+1] = "";
	char sta_ea[ETHER_ADDR_STR_LEN] = {0}; /* station address from event */
	struct ether_header *be_eth = NULL;
	wl_event_msg_t * be_event;
	uint16 be_eth_type;
	uint32 be_event_type;
	uint16 flags;
	uint32 status = ntohl(be->event.status);
	uint32 reason = ntohl(be->event.reason);
	uint32 auth   = htonl(be->event.auth_type);
	int ret;

	if (bytes < (int)sizeof(*be)) {
		CA_DBG("received bytes %d too short to contain a BRCM event\n", bytes);
		return BCME_BUFTOOSHORT;
	}

	be_eth = (struct ether_header *) (&(be->eth));
	be_eth_type = ntohs(be_eth->ether_type);

	if (be_eth_type != ETHER_TYPE_BRCM) {
		CA_ERR("ether_type: %d, Not a BRCM event\n", be_eth_type);
		return BCME_UNSUPPORTED;
	}

	be_event =  (wl_event_msg_t *) (&(be->event));
	be_event_type = ntohl(be_event->event_type);
	flags = ntohs(be_event->flags);
	status = ntohl(be_event->status);
	reason = ntohl(be_event->reason);
	auth = ntohl(be_event->auth_type);

	memcpy(ifname, be_event->ifname, IFNAMSIZ);
	ifname[IFNAMSIZ] = '\0';

	ether_etoa((uchar *) &be_event->addr, sta_ea);

	CA_DBG("event_type %u\n", be_event_type);

	if  (be_event_type != WLC_E_CEVENT) {
		ca_identify_bcm_event(cwksp, be_event_type, header, hsz);
		if (be_event_type == WLC_E_PRUNE) {
			CA_DBG("prune reason:%d/0x%08x\n", reason, reason);
			ca_identify_prune(cwksp, reason, header, hsz);
		}
		CA_LOG(cwksp, ca_ts, ifname, sta_ea, flags, status, reason, auth, at, dir, header);

		if (ca_d_verbose ==  CA_VERBOSE_DBG) {
			ca_hexdump_ascii(__FUNCTION__, (uint8 *)be, MIN(bytes, CA_PKT_DUMP_LEN));
		}

		return BCME_OK;
	}

	if (bytes < (int)(sizeof(*be) + sizeof(*ce))) {
		CA_DBG("received bytes %d too short to contain a Cevent\n", bytes);
		return BCME_BUFTOOSHORT;
	}

	if (bytes < (int)(sizeof(*be) + ce->length)) {
		CA_DBG("receivd bytes %d too short to include Cevent len %u\n", bytes, ce->length);
		return BCME_BUFTOOSHORT;
	}

	/*
	 * Packet logging is working only when CEVENT has data
	 */
	/*
	 * Coverity:
	 * Intentional range check starting at CEVENT_D2C_MT_AUTH_TX, defined as 0 today
	 * but may change in the future code.
	 */
	/* coverity[unsigned_compare] */
	if (CEVENT_DATA_LEN(ce) && IS_PKTLOG_PKT(ce)) {
		ca_process_pktlog(cwksp, ce->data, CEVENT_DATA_LEN(ce), ca_ts);
	}

	if ((ce->flags) & CEVENT_FRAME_DIR_RX) {
		snprintf(dir, sizeof(dir), "RX");
	} else if ((ce->flags) & CEVENT_FRAME_DIR_TX) {
		snprintf(dir, sizeof(dir), "TX");
	} else {
		snprintf(dir, sizeof(dir), "--");
	}

	snprintf(at, asz, CEVENT_ST2STR(ce->subtype));
	switch (ce->type) {
		case CEVENT_TYPE_A2D:
			ca_identify_a2d_d2a(cwksp, ce, header, hsz, at, asz);
			break;
		case CEVENT_TYPE_D2A:
			ca_identify_a2d_d2a(cwksp, ce, header, hsz, at, asz);
			break;
		case CEVENT_TYPE_A2C:
			header[0] = '\0';
			ca_identify_a2c(cwksp, ce, reason, header, hsz);
			break;
		case CEVENT_TYPE_D2C:
			ret = ca_identify_d2c_reason(cwksp, ce, reason, header, hsz, &(ce->flags));
			if (ret != BCME_OK) {
				header[0] = '\0';
			}
			break;
		default:
			snprintf(header, hsz, "Generic-Cevent");
			if (ca_d_verbose ==  CA_VERBOSE_DBG) {
				ca_hexdump_ascii(__FUNCTION__, (uint8 *) be,
						MIN(bytes, CA_PKT_DUMP_LEN));
			}
			break;
	}

	CA_DBG("event identified as %s", header);
	/*
	 * Coverity:
	 * Intentional range check starting at CEVENT_D2C_MT_AUTH_TX, defined as 0 today
	 * but may change in the future code.
	 */
	/* coverity[unsigned_compare] */
	if (!IS_ARP_PKT(ce)) {
		CA_LOG_CE(cwksp, ca_ts, ifname, sta_ea, flags, status, reason, auth, at, dir,
				header, ce);
	}

	return BCME_OK;
}
#if defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
#pragma GCC diagnostic pop
#endif

static int
ca_process_eapd_sock(ca_wksp_t *cwksp)
{
	int32 bytes;
	uint64 ca_ts = 0;	/* timestamp when received at cevent application */
	uint8 *buf = cwksp->pkt_eapd;
	const uint16 buf_max = sizeof(cwksp->pkt_eapd);

	if ((bytes = recv(cwksp->eapd_fd, buf, buf_max, 0)) < 0) {
		CA_DBG("recv bytes: %d\n", bytes);
		return BCME_ERROR;
	}
	CA_DBG("eapd socket received bytes: %d\n", bytes);
	if ((cwksp->flags & CA_WKSP_FLAG_PAUSE) != 0) {
		CA_DBG("paused; ignoring bytes: %d\n", bytes);
		return BCME_OK;
	}
	if (ca_d_verbose ==  CA_VERBOSE_DBG) {
		ca_hexdump_ascii(__FUNCTION__, buf, MIN(bytes, CA_PKT_DUMP_LEN));
	}
	ca_ts = ca_get_curr_time();
	CA_DBG("ca_ts %llums\n", ca_ts);

	if (cwksp->log_enable)
		return ca_process_eapd_pkt(cwksp, bytes, ca_ts);

	return BCME_OK;
}

/* process/recieve through the socket(s) */
int
ca_socket_process(ca_wksp_t *cwksp)
{
	fd_set fdset;		/* socket FD set for select */
	int32 fdmax;		/* sofket FD max */
	int32 width, status = 0;
	struct timeval tv = { .tv_sec = 0L, .tv_usec = 500000L }; /* total of 0.5s */

	if (!cwksp) {
		CA_DBG("cwksp NULL\n");
		return BCME_ERROR;
	}

	FD_ZERO(&fdset);
	fdmax = -1;

	if (cwksp->eapd_fd != CA_DEFAULT_FD) {
		FD_SET(cwksp->eapd_fd, &fdset);
		fdmax = cwksp->eapd_fd;
	}

	if (cwksp->cli_fd != CA_DEFAULT_FD) {
		FD_SET(cwksp->cli_fd, &fdset);
		fdmax = MAX(fdmax, cwksp->cli_fd);
	}

	width = fdmax + 1;

	/* check for data on enabled sockets */
	status = select(width, &fdset, NULL, NULL, &tv);

	if ((status == -1 && errno == EINTR) || (status == 0)) {
		return BCME_OK;
	}

	if (status <= 0) {
		CA_ERR("error from select: %d %s\n", errno, strerror(errno));
		return BCME_ERROR;
	}

	if (cwksp->eapd_fd !=  CA_DEFAULT_FD && FD_ISSET(cwksp->eapd_fd, &fdset)) {
		CA_DBG("socket receiving from EAPD\n");
		ca_process_eapd_sock(cwksp);
	}

	if (cwksp->cli_fd != CA_DEFAULT_FD && FD_ISSET(cwksp->cli_fd, &fdset)) {
		CA_DBG("socket receiving from CLI\n");
		ca_process_cli_sock(cwksp);
	}

	return BCME_OK;
}
