/*
 * Common code for wl command line utility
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wlu.h 878933 2026-09-14 02:36:00Z $
 */

#ifndef _wlu_h_
#define _wlu_h_

#include <bcmipv6.h>
#include <wlioctl.h>
#include "wlu_cmd.h"

#define RATE_6G_USAGE							\
"\tEither \"auto\", or a simple OFDM rate value:\n"			\
"\t6 9 12 18 24 36 48 54\n\n"						\
"\tOr options to specify legacy OFDM, HE, EHT or UHR rate:\n"		\
"\t-r R, --rate=R        : legacy OFDM rate\n"				\
"\t-e M[xS], --he=M[xS]  : HE rate M [0-11],\n"		\
"\t-t M[xS], --eht=M[xS] : EHT rate M [0-13],\n"	\
"\t-u M[xS], --uhr=M[xS] : UHR rate M [0-13, 17, 19, 20, 23],\n" \
"\t-s S, --ss=S          : HE/EHT/UHR Nss [1-8], number of spatial streams, default 1.\n" \
"\t                      : Only used with -e, -t or -u when MxS format is not used\n" \
"\t-p P, --ueqm=P        : Use Unequal QAM transmission, UHR only; valid for Nss > 1\n" \
"\t                      : Valid patterns P [0-3] dependent on number of spatial streams\n" \
"\t--stbc                : Use STBC expansion, otherwise no STBC\n"	\
"\t-l [L], --ldpc[=L]    : Set LDPC to level L. When no value for L is provided, 1 is assumed\n" \
"\t                      : Valid values for L are 0 (BCC), 1 (LDPC) and 2 (2xLDPC, UHR only)\n"	\
"\t-i, --hegi            : Guard interval. Different values for HE/EHT/UHR\n" \
"\t                      : For HE, EHT and UHR, cp_ltf combination allowed values (0,1,2,3)\n" \
"\t-b, --bandwidth       : transmit bandwidth MHz; 20, 40, 80, 160, 320\n" \
"\t--elr                 : Use Enhanced Long Range, UHR only; valid for mcs <= 1 and Nss == 1"

typedef struct {
	int8 pwr20;
	int8 pwr40;
	int8 pwr20in40;
	int8 pwr80;
	int8 pwr20in80;
	int8 pwr40in80;
	int8 pwr160;
	int8 pwr20in160;
	int8 pwr40in160;
	int8 pwr80in160;
	int8 pwr320;
	int8 pwr20in320;
	int8 pwr40in320;
	int8 pwr80in320;
	int8 pwr160in320;
	int8 pwrru26;
	int8 pwrru52;
	int8 pwrru106;
	int8 pwrru242;
	int8 pwrru484;
	int8 pwrru996;
	int8 pwrru996_2;
	int8 pwrru996_4;
	/* 11be Draft D1.3 36.3.2.2.2 Small size MRUs */
	int8 pwrmru52_26;		/* MRU 20/40/80/160/320MHz */
	int8 pwrmru106_26;		/* MRU 20/40/80/160/320MHz */
	/* 11be Draft D1.3 36.3.2.2.3 Large size MRUs */
	int8 pwrmru484_242;		/* MRU 80/160/320MHz */
	int8 pwrmru996_484;		/* MRU 160/320MHz */
	int8 pwrmru996_484_242;		/* MRU 160/320MHz */
	int8 pwrmru996_2_484;		/* MRU 320MHz */
	int8 pwrmru996_3;		/* MRU 320MHz */
	int8 pwrmru996_3_484;		/* MRU 320MHz */
	/* 11be Draft D1.3 Table 36-30 */
	int8 pwrpsu60in80;		/* EHT Punctured SU */
	int8 pwrpsu60in160;		/* EHT Punctured SU */
	int8 pwrpsu120in160;		/* EHT Punctured SU */
	int8 pwrpsu140in160;		/* EHT Punctured SU */
	int8 pwrpsu60in320;		/* EHT Punctured SU */
	int8 pwrpsu120in320;		/* EHT Punctured SU */
	int8 pwrpsu140in320;		/* EHT Punctured SU */
	int8 pwrpsu200in320;		/* EHT Punctured SU */
	int8 pwrpsu240in320;		/* EHT Punctured SU */
	int8 pwrpsu280in320;		/* EHT Punctured SU */
} txpwr_row_t;

extern const char *wlu_av0;

struct escan_bss {
	struct escan_bss *next;
	uint8 bss[];
};

/* parse common option */
extern int wl_option(char ***pargv, char **pifname, int *phelp);
extern void wlu_init(void);

/* print usage */
extern void wl_usage(FILE *fid, cmd_t *port_cmds);
extern void wl_cmds_usage(FILE *fid, cmd_t *port_cmds);

/* print helpers */
extern void wl_printlasterror(void *wl);
extern void wl_printint(int val);
extern void wl_ext_cap_ie_dump(bcm_tlv_t *ext_cap_ie);

/* check driver version */
extern int wl_check(void *wl);

/* returns major version from "wlc_ver" command */
extern int wlc_ver_major(void * wl);

extern void dump_bss_info(void *bi_generic);
extern cmd_func_t wl_phy_rate;
extern cmd_func_t wl_sta_report;
extern cmd_func_t wl_sta_supp_chan;
extern cmd_func_t wl_seq_start;
extern cmd_func_t wl_seq_stop;
extern cmd_func_t wl_bsscfg_int;
extern cmd_func_t wl_bcm_config;
extern cmd_func_t wl_rate;

/* return global ioctl_version */
extern int wl_get_ioctl_version(void);
/* return the address of bufstruct_wlu, global buf */
extern char *wl_get_buf(void);

extern chanspec_t wl_chspec_to_driver(chanspec_t chanspec);
extern chanspec_t wl_chspec_from_driver(chanspec_t chanspec);
extern uint32 wl_chspec32_to_driver(chanspec_t chanspec);
extern chanspec_t wl_chspec32_from_driver(uint32 chanspec32);
/* return TRUE if all the values in the array are uniformly the same */
extern void wl_txpwr_print_header(int8 channel_bandwidth, bool verbose, uint32 curpower_flag);
extern void wl_txpwr_print_row(const char *label, uint8 chains, txpwr_row_t powers,
	int8 unsupported_rate, int8 channel_bandwidth, bool verbose, uint32 curpower_flag);
extern int get_oui_bytes(uchar *oui_str, uchar *oui);

/* Format a ratespec for output of any of the wl_rate() iovars */
extern char* wl_rate_print(char *rate_buf, int rate_buf_len, uint32 rspec);
/* convert rate string in Mbit/s format, like "11", "5.5", to internal 500 Kbit/s units */
extern int rate_string2int(char *s);
/* convert rate internal 500 Kbits/s units to string in Mbits/s format, like "11", "5.5" */
extern char* rate_int2string(char *rate_buf, int val, int buf_len);

extern int wlu_reg3args(void *wl, cmd_t *cmd, char **argv);

/* register commands for a module */
extern void wl_module_cmds_register(cmd_t *cmds);

extern cmd_t *wlu_find_cmd(char *name);

/* wluc_module init functions */
extern void wluc_common_module_init(void);
extern void wluc_phy_module_init(void);
extern void wluc_wnm_module_init(void);
#define wluc_cac_module_init(a) do {} while (0)
extern void wluc_rrm_module_init(void);
extern void wluc_ap_module_init(void);
extern void wluc_omn_module_init(void);
extern void wluc_ampdu_module_init(void);
extern void wluc_ampdu_cmn_module_init(void);
extern void wluc_bcn_prot_module_init(void);
extern void wluc_bmac_module_init(void);
extern void wluc_ht_module_init(void);
extern void wluc_wds_module_init(void);
extern void wluc_keymgmt_module_init(void);
extern void wluc_scan_module_init(void);
extern void wluc_obss_module_init(void);
extern void wluc_prot_obss_module_init(void);
extern void wluc_lq_module_init(void);
extern void wluc_mlo_module_init(void);
extern void wluc_seq_cmds_module_init(void);
extern void wluc_btcx_module_init(void);
extern void wluc_led_module_init(void);
extern void wluc_interfere_module_init(void);
extern void wluc_ltecx_module_init(void);
extern void wluc_pkt_filter_module_init(void);
extern void wluc_mfp_module_init(void);
#ifdef WL_EPP
extern void wluc_epp_module_init(void);
#endif /* WL_EPP */
extern void wluc_ota_module_init(void);
extern void wluc_bssload_module_init(void);
extern void wluc_stf_module_init(void);
extern void wluc_offloads_module_init(void);
extern void wluc_tpc_module_init(void);
extern void wluc_keep_alive_module_init(void);
extern void wluc_p2p_module_init(void);
extern void wluc_proxd_module_init(void);
extern void wluc_p2po_module_init(void);
extern void wluc_anqpo_module_init(void);
extern void wluc_he_module_init(void);
extern void wluc_twt_module_init(void);
extern void wluc_mbo_module_init(void);
extern void wluc_oce_module_init(void);
extern void wluc_qosmgmt_module_init(void);
extern void wluc_lsa_module_init(void);
extern void wluc_esp_module_init(void);
extern void wluc_perf_utils_module_init(void);

extern int hexstrtobitvec(const char *cp, uchar *bitvec, int veclen);

extern int get_counter_offset(char *name, uint32 *offset, uint8 counter_ver);
extern int print_counter_help(uint8 counter_ver);

extern void wluc_eht_module_init(void);
extern void wluc_wcm_module_init(void);
#ifdef WLSAS
extern void wluc_sas_module_init(void);
#endif
extern void wluc_uhr_module_init(void);

extern void wluc_pasn_module_init(void);

/* wl functions used by the ndis wl. */
struct ipv4_addr;	/* forward declaration */
extern cmd_func_t wl_int;
extern cmd_func_t wl_macfltr_dump;

extern void wl_printlasterror(void *wl);
extern bool wc_cmd_check(const char *cmd);
extern int fsize(void *fp);

#define WL_IOV_BATCH_DELIMITER		"+"
#define RATE_STR_LEN			128

extern void wluc_ecounters_module_init(void);

#ifdef WL_PLATCFG
extern void wluc_platcfg_module_init(void);
#endif /* WL_PLATCFG */

extern int wlu_cap_get(void *wl, char *outbuf, uint16 len);

#ifdef BCMDLL
#ifdef LOCAL
extern FILE *dll_fd;
#else
extern void * dll_fd_out;
extern void * dll_fd_in;
#endif
#undef printf
#undef fprintf
#define printf printf_to_fprintf	/* printf to stdout */
#define fprintf fprintf_to_fprintf	/* fprintf to stderr */
extern void fprintf_to_fprintf(FILE * stderror, const char *fmt, ...);
extern void printf_to_fprintf(const char *fmt, ...);
extern void raw_puts(const char *buf, void *dll_fd_out);
#define	fputs(buf, stdout) raw_puts(buf, dll_fd_out)
#endif /* BCMDLL */

#define	PRNL()		pbuf += sprintf(pbuf, "\n")

#define SROM_PAVAR		28	/* For pavars, unit is uint */

/* useful macros */
#ifndef ARRAYSIZE
#define ARRAYSIZE(a)  (sizeof(a)/sizeof(a[0]))
#endif /* ARRAYSIZE */

/* buffer length needed for wl_format_ssid
 * 32 SSID chars, max of 4 chars for each SSID char "\xFF", plus NULL
 */
#ifndef SSID_FMT_BUF_LEN
#define SSID_FMT_BUF_LEN (4*32+1)	/* Length for SSID format string */
#endif

#if !defined(WL_DUMP_BUF_LEN)
#if defined(BWL_SMALL_WLU_DUMP_BUF)
#define WL_DUMP_BUF_LEN (4 * 1024)
#else
#define WL_DUMP_BUF_LEN (255 * 1024)
#endif /* BWL_SMALL_WLU_DUMP_BUF */
#endif /* WL_DUMP_BUF_LEN */

#ifdef linux
#define ESCAN_EVENTS_BUFFER_SIZE 2048
#endif /* linux */

#define CMDLINESZ		80
#define USAGE_ERROR  -1		/* Error code for Usage */
#define CMD_DEPRECATED -4 /* Commands that are functionally deprecated or don't provide
			   * a useful value to a specific OS port of wl
			   */

/* integer output format */
#define INT_FMT_DEC	0	/* signed integer */
#define INT_FMT_UINT	1	/* unsigned integer */
#define INT_FMT_HEX	2	/* hexdecimal */

#define DIV_QUO(num, div) ((num)/div)  /* Return the quotient of division to avoid floats */
#define DIV_REM(num, div) (((num%div) * 100)/div) /* Return the remainder of division */

/* command line argument usage */
#define CMD_ERR	-1	/* Error for command */
#define CMD_OPT	0	/* a command line option */
#define CMD_WL	1	/* the start of a wl command */

#define LED_MAX_INDEX          16      /* index limitation for cmd ledbh */
#define LED_BCM6718_MAX_INDEX  18      /* BCM6718 index limitation for cmd ledbh */

#ifdef WL_SCAN_BEACON_DELAY
#define SCAN_USAGE_TYPE "\t-t ST, --scan_type=ST\t[active|passive|prohibit|offchan|hotspot|" \
"[ac|ps|pr][bd][pd][pb]] scan type\n"
#else
#define SCAN_USAGE_TYPE "\t-t ST, --scan_type=ST\t[active|passive|prohibit|offchan|hotspot] "\
"scan type\n"
#endif /* WL_SCAN_BEACON_DELAY */

#ifdef WL_SCAN_TX
#define SCAN_USAGE_TX "\n\t--scan_tx=N\t\tnumber of mgmt frames per scanned channel"
#else
#define SCAN_USAGE_TX ""
#endif /* WL_SCAN_TX */

#define SCAN_USAGE	"" \
"\tDefault to an active scan across all channels for any SSID.\n" \
"\tOptional arg: SSIDs, list of [up to 10] SSIDs to scan (comma or space separated).\n" \
"\tOptions:\n" \
"\t-s S, --ssid=S\t\tSSIDs to scan\n" \
SCAN_USAGE_TYPE \
"\t--bss_type=BT\t\t[bss/infra|ibss/adhoc] bss type to scan\n" \
"\t-b MAC, --bssid=MAC\tparticular BSSID MAC address to scan, xx:xx:xx:xx:xx:xx\n" \
"\t-n N, --nprobes=N\tnumber of probes per scanned channel\n" \
"\t-a N, --active=N\tdwell time per channel for active scanning\n" \
"\t-p N, --passive=N\tdwell time per channel for passive scanning\n" \
"\t-h N, --home=N\t\tdwell time for the home channel between channel scans\n" \
"\t-c L, --chanspecs=L\tcomma or space separated list of chanspecs to scan\n" \
"\t-x N, --sh_ssid=N\tcomma separated hexa decimal values of short ssids to scan\n" \
"\t-P N, --PSC=N\t\t scan only PSC channels\n" \
"\t-R N, --RNR=N\t\t scan only RNR channels\n" \
"\t-F N, --FULLSCAN=N\t\t scan all channels\t" \
SCAN_USAGE_TX

#define WL_EVENT_TIMEOUT 10 /* Timeout in second for event from driver */
#define MAX_SUBCOUNTER_SUPPORTED	64 /* Max subcounters supported. */

#define DINGO_FW_REV 0x9000000

/* Number of legacy TX FIFOs. The value should match the one in d11.h */
#define NFIFO_LEGACY	6

#define BCM_CONFIG_ARRAY_SIZE 10

#define OUI_STR_SIZE	8	/* OUI string size */
#define MAX_OUI_SIZE	3	/* MAX  OUI size */
#define MAX_BYTE_CHARS	2	/* MAX num chars */
#define MAX_DATA_COLS	16	/* MAX data cols */

#define RADIO_CORE_SYN                           (0x0 << 12)
#define RADIO_CORE_TX0                           (0x2 << 12)
#define RADIO_CORE_TX1                           (0x3 << 12)
#define RADIO_CORE_RX0                           (0x6 << 12)
#define RADIO_CORE_RX1                           (0x7 << 12)
#define RADIO_CORE_CR0                           (0x0 << 10)
#define RADIO_CORE_CR1                           (0x1 << 10)
#define RADIO_CORE_CR2                           (0x2 << 10)
#define RADIO_CORE_ALL                           (0x3 << 10)
#define RADIO_2069_CORE_CR0                      (0x0 << 9)
#define RADIO_2069_CORE_CR1                      (0x1 << 9)
#define RADIO_2069_CORE_CR2                      (0x2 << 9)
#define RADIO_2069_CORE_CR3                      (0x3 << 9)
#define RADIO_2069_CORE_PLL                      (0x4 << 9)
#define RADIO_2069_CORE_PLL0                     (0x4 << 9)
#define RADIO_2069_CORE_PLL1                     (0x5 << 9)
#define RADIO_2069_CORE_ALL                      (0x6 << 9)

/* Technically, olpc thresholds can be any positive or negative value. Realistically,
  * thresholds will never be lower than rx power detection levels, (e.g. 802.11k RCPI)
  */
#define WL_OLPC_THRESH_INVALID	(-110)

#define WL_EVENTING_MASK_MAX_LEN	64
#define WL_EVENTINT_MAX_GET_SIZE	(WL_EVENTING_MASK_MAX_LEN + EVENTMSGS_EXT_STRUCT_SIZE)

/* WLC_VER_MAJOR for KUDU */
#define KUDU_WLC_VER_MAJOR		9
#define SCAN_6G_RNR	1
#define SCAN_6G_PSC	2
#define SCAN_6G_ALL	4
int ota_loadtest(void *wl, char *command, char **argv);
void wl_otatest_display_skip_test_reason(int8 skip_test_reason);
chanspec_t wl_chspec_to_legacy(chanspec_t chspec);
int process_cal_data(void *wl, char *calfn);
int process_cal_dump(void *wl, char *fname_txcal, char *fname_rxcal);
int8 wl_txcal_mode(void *wl);
int wlu_var_getbuf_minimal(void *wl, const char *iovar, void *param, int param_len, void **bufptr);
int wlu_var_setbuf_med(void *wl, const char *iovar, void *param, int param_len);
int wl_subcounters(void *wl, cmd_t *cmd, char **argv);
void prcnt_init(void);
int wl_counters(void *wl, cmd_t *cmd, char **argv);
int wl_ifstats_counters(void *wl, cmd_t *cmd, char **argv);
int wl_if_counters_before_ifstats(void *wl, cmd_t *cmd, char **argv);
int wl_if_counters(void *wl, cmd_t *cmd, char **argv);
int wl_delta_stats(void *wl, cmd_t *cmd, char **argv);
int wl_clear_counters(void *wl, cmd_t *cmd, char **argv);
void wl_ota_display_test_option(wl_ota_test_args_t *test_arg, int16 cnt);

/*
 * Country names and abbreviations from ISO 3166
 */
typedef struct {
	const char *name;	/* Long name */
	const char *abbrev;	/* Abbreviation */
} cntry_name_t;
cntry_name_t * wlc_cntry_abbrev_to_country(const char *abbrev);

#endif /* _wlu_h_ */
