/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

/*
 * WBD Log Access module
 */


#ifndef _GNU_SOURCE
#define _GNU_SOURCE // for strptime
#endif  /* _GNU_SOURCE */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>

#include "util.h"
#include "list.h"
#include "wbd_access.h"
#include "history.h"

#include "bcmnvram.h"
#include "nvram_api.h"
#include "genutil_bcmstdlib_s.h"

/* ============  Global Var  ============ */

#define WBD_DATE_TIME_FORMAT	"%Y:%m:%d %X"
#define WBD_DATE_TIME_LEN	(19) //Length of "2020:03:24 10:52:58"

#define DIFFTIME(t2, t1) (difftime(t2, t1))

WBD_LOG_CLASSIFY_PATTERN classify_pattern[] =
{
	{WBD_LOG_TYPE_ASSO, CLI_CMD_LOGS_ASSOC, NULL, REGPATN_LOGS_ASSOC, classify_stainfo_fill},
	{WBD_LOG_TYPE_DIASSO, CLI_CMD_LOGS_DISASSOC, NULL, REGPATN_LOGS_DISASSOC,
		classify_stainfo_fill},
	{WBD_LOG_TYPE_STEER, CLI_CMD_LOGS_STEER, NULL, REGPATN_LOGS_STEER, classify_steerinfo_fill},
	{WBD_LOG_TYPE_STEER_RESP, CLI_CMD_LOGS_STEER_RESP, NULL, REGPATN_LOGS_STEER_RESP,
		classify_steerinfo_fill},
	{WBD_LOG_TYPE_STEER_TBSS, CLI_CMD_LOGS_STEER_RESP_TBSS, NULL, REGPATN_LOGS_STEER_RESP_TBSS,
		classify_steerinfo_fill},
	{WBD_LOG_TYPE_STEER_NORESP, CLI_CMD_LOGS_STEER_NO_RESP, NULL, REGPATN_LOGS_STEER_NO_RESP,
		classify_steerinfo_fill},
	{WBD_LOG_TYPE_MAX, NULL, NULL, NULL, NULL}
};

time_t last_change_timestamp;
time_t last_timestamp;

WBD_LOG_ENTRY *lastest_entry = NULL;

LIST_HEAD(steer_monitor_list);

/* ============  Global Var  ============ */

/*
	1. Last entry for wbd log by timestamp. (Do we need save whole previous log ?)
	2. wbd log Timestamp alignment and update entry.
	3. Wbd log parse : STEER , ASSOC event :
		CLI_CMD_LOGS_ASSOC
		CLI_CMD_LOGS_DISASSOC
		CLI_CMD_LOGS_STEER
		CLI_CMD_LOGS_STEER_RESP
		CLI_CMD_LOGS_STEER_RESP_TBSS
		CLI_CMD_LOGS_STEER_NO_RESP
	4. Generate event ( Notify Event ? , or send to Database ? ) , Trigger 1905 DM collect.
	5. Steer station state monitor, generate steer success event.
*/

/* Returns current local time in YYYY:MM:DD HH:MM:SS format. */
char* get_formated_local_time(char* buf, int size)
{
	struct timeval tv;
	struct tm *tm_info;

	gettimeofday(&tv, NULL);
	tm_info = localtime(&(tv.tv_sec));
	strftime(buf, size, WBD_DATE_TIME_FORMAT, tm_info);

	return buf;
}


int parse_time(char *date_string, time_t *timestamp)
{
	int ret = RET_FAIL;

	if (date_string && timestamp)
	{
		struct tm tm_info = {0};
		char *s = NULL;

		s = strptime(date_string, WBD_DATE_TIME_FORMAT, &tm_info);
		if (s == NULL) {
			ERROR("Cannot parse date : %s", date_string);
			return ret;
		}
#if 0
		DEBUG("Parse %s", date_string);
		DEBUG("year: %d month: %d day:%d;",
		tm_info.tm_year + 1900, tm_info.tm_mon, tm_info.tm_mday);
		DEBUG("hour: %d min: %d sec: %d",
			tm_info.tm_hour, tm_info.tm_min, tm_info.tm_sec);
		DEBUG("week day: %d year day: %d\n", tm_info.tm_wday, tm_info.tm_yday);
#endif
		*timestamp = mktime(&tm_info);
		ret = RET_OK;
	}

	return ret;
}


void* steer_monitor_get(char *mac)
{
	struct list_head *pos = NULL;
	STEER_STA_STATE *sta = NULL, *found_sta = NULL;

	LIST_FOR_EACH(&steer_monitor_list, pos)
	{
		sta = bcontainer_of(pos, STEER_STA_STATE, hook);
		if (!strcmp(mac, sta->sta_mac))
		{
			found_sta = sta;
			break;
		}
	}

	return found_sta;
}


void steer_monitor_add(STEER_STA_STATE *sta)
{
	list_add(&steer_monitor_list, &(sta->hook));
	return;
}


void steer_monitor_del(STEER_STA_STATE *sta)
{
	list_del(&(sta->hook));
	return;
}


void steer_monitor_expire()
{
	struct list_head *pos = NULL, *pos_tmp  = NULL;
	STEER_STA_STATE *sta = NULL;
	time_t curr_timestamp;

	curr_timestamp = time(NULL);

	LIST_FOR_EACH_SAFE(&steer_monitor_list, pos, pos_tmp)
	{
		sta = bcontainer_of(pos, STEER_STA_STATE, hook);

		if (DIFFTIME(curr_timestamp, sta->timestamp) > STA_STEER_TIMEOUT)
		{
			steer_monitor_del(sta);

#if 1
			DEBUG(" STEER fail !! flag:0x%04X %s from %s to %s",
				sta->flag,
				sta->sta_mac,
				sta->src_bss_mac,
				sta->dst_bss_mac);
#endif
			{
			ROAM_LOG_EVENT ev = {0};

			ev.type = ROAM_EVENT_STEER;
			ev.timestamp = curr_timestamp;

			ev.steer_info.result = 0;
			ev.steer_info.trigger = 0;

			ev.steer_info.duration = 0;

			(void)strlcpy(ev.steer_info.sta_mac, sta->sta_mac,
					sizeof(ev.steer_info.sta_mac));
			(void)strlcpy(ev.steer_info.src_bss_mac, sta->src_bss_mac,
					sizeof(ev.steer_info.src_bss_mac));
			(void)strlcpy(ev.steer_info.dst_bss_mac, sta->dst_bss_mac,
					sizeof(ev.steer_info.dst_bss_mac));

			roam_log_genarate_event(&ev);
			}

			free(sta);
			break;
		}
	}

	return;
}


/* Station steer state machine for generate real steer event
	1. [STEER START] --> [STEER_RESP | STEER_NORESP | STEER_RESP_TBSS] -->
		[ASSO + DIASSO] --> [STEER OK]
	2. [STEER START] --> [STEER_RESP + REJECT] --> [STEER FAIL]
*/

void steer_event_handle(WBD_LOG_ENTRY *entry)
{
	if (entry && entry->classify_data)
	{
		STEER_STA_STATE *sta = NULL;
		WBD_LOG_CLASSIFY_DATA *classify = entry->classify_data;

		DEBUG("Enter");

		DEBUG("classify:%p", classify);
		DEBUG("type:%s", WBD_LOG_TYPE_STRING[(classify->type)]);

#if 1
		switch (classify->type)
		{
			case WBD_LOG_TYPE_STEER:
				/* 1. Allocate monitor entry for Add STA with src/dst BSS
				      to Monitor list
				   2. Set monitor entry expire timestamp
				*/
#if 1
				if ((sta = (STEER_STA_STATE *)steer_monitor_get
					(classify->steer_info.sta_mac)) == NULL)
				{
					DEBUG("ALLOC");
					sta = malloc(sizeof(STEER_STA_STATE));
					bzero(sta, sizeof(STEER_STA_STATE));
					steer_monitor_add(sta);
				} else
				{
					DEBUG("EXIST");
					/* exist monitor entry !? double sent BTM ? */
				}

				if (sta)
				{
					DEBUG("FILL");
					(void)strlcpy(sta->sta_mac,
							classify->steer_info.sta_mac,
							sizeof(sta->sta_mac));
					(void)strlcpy(sta->src_bss_mac,
							classify->steer_info.src_bss_mac,
							sizeof(sta->src_bss_mac));
					(void)strlcpy(sta->dst_bss_mac,
							classify->steer_info.dst_bss_mac,
							sizeof(sta->dst_bss_mac));
					sta->timestamp = classify->timestamp;
					sta->flag |= STA_STEER_START;
				}
#endif /* 1 */
				break;

			case WBD_LOG_TYPE_STEER_RESP:
			case WBD_LOG_TYPE_STEER_TBSS:
			case WBD_LOG_TYPE_STEER_NORESP:
#if 1
			/* Set response flag in sta monitor enrty */
			if ((sta = steer_monitor_get(classify->steer_info.sta_mac)) != NULL)
			{
				sta->flag |= ((classify->type) == WBD_LOG_TYPE_STEER_NORESP) ?
					STA_STEER_NORESP : STA_STEER_RESP;

				if ((sta->flag & (STA_STEER_RESP)) != 0)
				{ /* Resp is Reject, mean steer cancealed .. */

					if (classify->steer_info.reject)
					{
						/* Steer done, stop monitor */
#if 1
						DEBUG(" STEER fail !! flag:0x%04X %s from %s to %s",
							sta->flag,
							sta->sta_mac,
							sta->src_bss_mac,
							sta->dst_bss_mac);
#endif
						{
						ROAM_LOG_EVENT ev = {0};

						ev.type = ROAM_EVENT_STEER;
						ev.timestamp = classify->timestamp;

						ev.steer_info.result  = 0;
						ev.steer_info.trigger = 0;

						ev.steer_info.duration = 0;

						(void)strlcpy(ev.steer_info.sta_mac, sta->sta_mac,
								sizeof(ev.steer_info.sta_mac));
						(void)strlcpy(ev.steer_info.src_bss_mac,
								sta->src_bss_mac,
								sizeof(ev.steer_info.src_bss_mac));
						(void)strlcpy(ev.steer_info.dst_bss_mac,
								sta->dst_bss_mac,
								sizeof(ev.steer_info.dst_bss_mac));

						roam_log_genarate_event(&ev);
						}

						steer_monitor_del(sta);
						free(sta);
					}
				}
			}
#endif /* 1 */
			break;

			case WBD_LOG_TYPE_ASSO:
			case WBD_LOG_TYPE_DIASSO:
			/* 1. Set ASSO/DISSO flag if there have entry in monitor enrty,
			   2. if ASSO BSS = dst BSS ,Generate steer SUCCESS notify.
			   3. clear monitor enrty once STEER|ASSO|DISSO bit be set.
			   4. Release monitor enrty.
			*/
			if ((sta = steer_monitor_get(classify->sta_info.sta_mac)) != NULL)
			{
				sta->flag |= ((classify->type) == WBD_LOG_TYPE_ASSO) ?
					STA_STEER_ASSO : STA_STEER_DIASSO;
				if ((sta->flag & (STA_STEER_START|STA_STEER_ASSO)) ==
					(STA_STEER_START|STA_STEER_ASSO))
				{
					if (!strcmp((classify->sta_info.bss_mac), sta->dst_bss_mac))
					{
						/* Steer successful */

#if 1
						DEBUG("STEER successful !! "
							"flag:0x%04X %s from %s to %s",
							sta->flag,
							sta->sta_mac,
							sta->src_bss_mac,
							sta->dst_bss_mac);
#endif
						/* Generate Steer Event for history list */
						{
						ROAM_LOG_EVENT ev = {0};

						ev.type = ROAM_EVENT_STEER;
						ev.timestamp = classify->timestamp;

						ev.steer_info.result  = 1;
						ev.steer_info.trigger = 0;

						ev.steer_info.duration =
							DIFFTIME(classify->timestamp,
								sta->timestamp);

						(void)strlcpy(ev.steer_info.sta_mac, sta->sta_mac,
								sizeof(ev.steer_info.sta_mac));
						(void)strlcpy(ev.steer_info.src_bss_mac,
								sta->src_bss_mac,
								sizeof(ev.steer_info.src_bss_mac));
						(void)strlcpy(ev.steer_info.dst_bss_mac,
								sta->dst_bss_mac,
								sizeof(ev.steer_info.dst_bss_mac));

						roam_log_genarate_event(&ev);
						}

						/* Steer done, stop monitor */
						steer_monitor_del(sta);
						free(sta);
					}
				}
			}
			break;

			default:
				/* Non-interest event , ignore */
				break;
		}
#endif /* 1 */
	}

	DEBUG("Exit");
}

int classify_stainfo_fill(WBD_LOG_ENTRY *entry, WBD_LOG_CLASSIFY_PATTERN *pat)
{
	int scan_arg_cnt = 0;
	char *log_str = NULL;
	char *format_str = NULL;
	unsigned char mac_byte[2][MAC_LEN] = {0};
	WBD_LOG_CLASSIFY_DATA *classify_data = NULL;

	if (entry && pat)
	{
		log_str = (entry->raw_str) + WBD_DATE_TIME_LEN;
		format_str = (pat->parse_format)+2;

		scan_arg_cnt = sscanf(log_str, format_str,
			MACBYTE_PER_CHARPTR(mac_byte[0]),
			MACBYTE_PER_CHARPTR(mac_byte[1]));

		DEBUG("scan_arg_cnt=%d", scan_arg_cnt);

		classify_data = malloc(sizeof(WBD_LOG_CLASSIFY_DATA));

		if (classify_data)
		{
			entry->classify_data = classify_data;
			classify_data->type = WBD_LOG_TYPE_MAX;

			bzero(classify_data, sizeof(WBD_LOG_CLASSIFY_DATA));

			classify_data->type = (pat->type);
			classify_data->timestamp = entry->timestamp;

			snprintf(classify_data->sta_info.sta_mac,
				sizeof(classify_data->sta_info.sta_mac),
				"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
				MACBYTE_PER_CHAR(mac_byte[0]));

			snprintf(classify_data->sta_info.bss_mac,
				sizeof(classify_data->sta_info.bss_mac),
				"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
				MACBYTE_PER_CHAR(mac_byte[1]));

			DEBUG("%s: BSS=%s STA=%s",
				WBD_LOG_TYPE_STRING[classify_data->type],
				classify_data->sta_info.bss_mac,
				classify_data->sta_info.sta_mac);

			{
			ROAM_LOG_EVENT ev = {0};
			ev.type = ROAM_EVENT_ASSO;
			ev.timestamp = classify_data->timestamp;
			ev.sta_info.assoc = (classify_data->type == WBD_LOG_TYPE_ASSO) ? 1 : 0;
			(void)strlcpy(ev.sta_info.sta_mac, classify_data->sta_info.sta_mac,
					sizeof(ev.sta_info.sta_mac));
			(void)strlcpy(ev.sta_info.bss_mac, classify_data->sta_info.bss_mac,
					sizeof(ev.sta_info.bss_mac));
			roam_log_genarate_event(&ev);
			}

		}
	}

	return RET_OK;
}


int classify_steerinfo_fill(WBD_LOG_ENTRY *entry, WBD_LOG_CLASSIFY_PATTERN *pat)
{
	int scan_arg_cnt = 0;
	char *log_str = NULL;
	char *format_str = NULL;
	unsigned char mac_byte[3][MAC_LEN] = {0};
	WBD_LOG_CLASSIFY_DATA *classify_data = NULL;

	if (entry && pat)
	{
		log_str = (entry->raw_str) + WBD_DATE_TIME_LEN;
		format_str = (pat->parse_format)+2;
		classify_data = malloc(sizeof(WBD_LOG_CLASSIFY_DATA));

		if (classify_data)
		{
			entry->classify_data = classify_data;
			classify_data->type = WBD_LOG_TYPE_MAX;

			bzero(classify_data, sizeof(WBD_LOG_CLASSIFY_DATA));

			classify_data->type = (pat->type);
			classify_data->timestamp = entry->timestamp;

			switch (classify_data->type)
			{
				case WBD_LOG_TYPE_STEER:
					scan_arg_cnt = sscanf(log_str, format_str,
						MACBYTE_PER_CHARPTR(mac_byte[0]),
						MACBYTE_PER_CHARPTR(mac_byte[1]),
						MACBYTE_PER_CHARPTR(mac_byte[2]));

					snprintf(classify_data->steer_info.sta_mac,
						sizeof(classify_data->steer_info.sta_mac),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[0]));

					snprintf(classify_data->steer_info.src_bss_mac,
						sizeof(classify_data->steer_info.src_bss_mac),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[1]));

					snprintf(classify_data->steer_info.dst_bss_mac,
						sizeof(classify_data->steer_info.dst_bss_mac),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[2]));

					DEBUG("%s: STA=%s SRC_BSS=%s DST_BSS=%s",
						WBD_LOG_TYPE_STRING[classify_data->type],
						classify_data->steer_info.sta_mac,
						classify_data->steer_info.src_bss_mac,
						classify_data->steer_info.dst_bss_mac);

					break;

				case WBD_LOG_TYPE_STEER_RESP:
				{
					char resp_str[32] = {0};

					scan_arg_cnt = sscanf(log_str, format_str,
						MACBYTE_PER_CHARPTR(mac_byte[0]),
						resp_str,
						&(classify_data->steer_info.reject));

					snprintf(classify_data->steer_info.sta_mac,
						sizeof(classify_data->steer_info.sta_mac),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[0]));

					classify_data->steer_info.resp = 1;
					if (strstr(resp_str, "Reject") != NULL)
					{
						classify_data->steer_info.reject = 1;
					}

					DEBUG("%s: STA=%s %s[%d]",
						WBD_LOG_TYPE_STRING[classify_data->type],
						classify_data->steer_info.sta_mac,
						resp_str,
						classify_data->steer_info.reject);
				}
				break;

				case WBD_LOG_TYPE_STEER_TBSS:
				{
					char resp_str[32] = {0};

					scan_arg_cnt = sscanf(log_str, format_str,
						MACBYTE_PER_CHARPTR(mac_byte[0]),
						resp_str,
						&(classify_data->steer_info.reject),
						MACBYTE_PER_CHARPTR(mac_byte[1]));

					snprintf(classify_data->steer_info.sta_mac,
						sizeof(classify_data->steer_info.sta_mac),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[0]));

#if 0  //Ignore TBSS info, we have it from STEER Request before.
					sprintf(classify_data->steer_info.dst_bss_mac,
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[1]));
#endif

					classify_data->steer_info.resp = 1;

					if (strstr(resp_str, "Reject") != NULL)
					{
						classify_data->steer_info.reject = 1;
					}

					DEBUG("%s: STA=%s %s[%d] TBSS=%s",
						WBD_LOG_TYPE_STRING[classify_data->type],
						classify_data->steer_info.sta_mac,
						resp_str,
						classify_data->steer_info.reject,
						classify_data->steer_info.dst_bss_mac);
				}
				break;

				case WBD_LOG_TYPE_STEER_NORESP:
				{
					scan_arg_cnt = sscanf(log_str, format_str,
						MACBYTE_PER_CHARPTR(mac_byte[0]));

					snprintf(classify_data->steer_info.sta_mac,
						sizeof(classify_data->steer_info.sta_mac),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX",
						MACBYTE_PER_CHAR(mac_byte[0]));

					classify_data->steer_info.resp = 0;

					DEBUG("%s: STA=%s",
						WBD_LOG_TYPE_STRING[classify_data->type],
						classify_data->steer_info.sta_mac);
				}
				break;

				default:
					break;

			}
			DEBUG("scan_arg_cnt=%d", scan_arg_cnt);
		}
	}

	return RET_OK;
}


/* Classify log to difference catalog by pattern */

void wbd_log_classify(WBD_LOG_ENTRY *entry)
{
	char *log_str = NULL;

	WBD_LOG_CLASSIFY_PATTERN *pattern = classify_pattern;

	DEBUG("Enter");

	//Trim Date time at start of line : 2020:03:24 10:52:58
	log_str = (entry->raw_str) + WBD_DATE_TIME_LEN;

	while (pattern && (pattern->type != WBD_LOG_TYPE_MAX))
	{
		if (!pattern->regex)
		{
			pattern->regex = regex_compile(pattern->regex_pattern);
		}

		if (pattern->regex)
		{
			//Check input string match pattern or not
			if (regex_match(pattern->regex, log_str))
			{
				//if matched, call fill callback and break;
				DEBUG("MATCH TYPE:%s", WBD_LOG_TYPE_STRING[pattern->type]);
				DEBUG("raw_str:%s", entry->raw_str);
				if (pattern->fill_cb)
					(pattern->fill_cb)(entry, pattern);
				//entry
				break;
			} else
			{
				//DEBUG("MISMATCH TYPE:%s", WBD_LOG_TYPE_STRING[pattern->type]);
				//DEBUG("log_str:%s", log_str);
			}
		}

		pattern++;
	}

	DEBUG("Exit");
}

int log_entry_parse(char *log_str, WBD_LOG_ENTRY *entry)
{
	int ret = RET_FAIL;
	char time_str[WBD_DATE_TIME_LEN+1] = {0};

	//DEBUG("Enter:");

	if (log_str && entry)
	{
		/*
		* Example of the log_str:
		* "2025:09:04 09:07:25 MAP Init Start: DeviceID 02:90:4c:56:70:e9"
		*/
		(void)strlcpy(time_str, log_str, sizeof(time_str));
		if (RET_OK == parse_time(time_str, &(entry->timestamp)))
		{
			entry->raw_str = log_str; //keep log str
			ret = RET_OK;
		} else
		{
			ERROR("Time parse error :%s", time_str);
		}
	}
	return ret;
}


void log_entry_dump(WBD_LOG_ENTRY *entry)
{
	if (entry)
	{
		char buff[20];
		struct tm * timeinfo;
		timeinfo = localtime(&entry->timestamp);
		strftime(buff, sizeof(buff), "%b %d %H:%M:%S", timeinfo);

		DEBUG("log_entry: Time:%s raw_str:%s", buff, entry->raw_str);
	}
}


void* log_entry_alloc(void)
{
	void *ptr = NULL;
	if ((ptr = malloc(sizeof(WBD_LOG_ENTRY))))
	{
		bzero(ptr, sizeof(WBD_LOG_ENTRY));
	}

	return ptr;
}


int log_entry_release(void* ptr)
{
	int ret = RET_FAIL;
	if (ptr)
	{
		WBD_LOG_ENTRY *entry = NULL;
		entry = (WBD_LOG_ENTRY *)ptr;
		if (entry->raw_str)
			free(entry->raw_str);

		if (entry->classify_data)
			free(entry->classify_data);

		free(entry);
		ret = RET_OK;
	}
	return ret;
}


WBD_LOG_ENTRY *log_entry_clone(WBD_LOG_ENTRY *entry)
{
	WBD_LOG_ENTRY *clone_entry = NULL;

	if (entry)
	{
		if ((clone_entry = log_entry_alloc()))
		{
			(void)memcpy_s(clone_entry, sizeof(WBD_LOG_ENTRY),
					entry, sizeof(WBD_LOG_ENTRY));

			clone_entry->classify_data = NULL;
			clone_entry->raw_str = NULL;

			if (entry->raw_str)
				clone_entry->raw_str = strdup(entry->raw_str);
		}
	}
	return clone_entry;
}

//Move to next start of line
off_t next_newline(FILE *fp, off_t begin, off_t end)
{
	off_t off;
	int ch;

	if (begin >= end && end > 0)
	{
		if (fseeko(fp, begin, SEEK_SET) != 0)
		{
			ERROR("fseeko failed");
			return -1;
		}
		off = begin;
	} else {
		off = ftello(fp);
	}

	while (off <= end)
	{
		ch = fgetc(fp);
		if (ch == EOF)
		{
			break;
		}
		if (ch == '\n')
		{
			break;
		}
		off++;
	}

	return off;
}


int wbd_log_collect(void)
{
	static char *cli_cmd = "wb_cli -m logs";

	int ret = RET_FAIL;
	FILE *fp = NULL;
	size_t line_sz = 0;
	char *line_str = NULL;
	ssize_t nread = 0;
	int aligned = 0;
	WBD_LOG_ENTRY *entry = NULL;

	WBD_LOG_ENTRY *final_entry = NULL;

	DEBUG("Enter: %s", __TIME__);

	//Try to expire Steer monitor first
	steer_monitor_expire();

	//wbd log Timestamp alignment and parse entry.
	fp = popen(cli_cmd, "r");
	if (fp != NULL)
	{
		line_str = NULL;
		line_sz = 0;

		DEBUG("parsed lastest_entry:%p", lastest_entry);
		if (!lastest_entry)
			aligned = 1;

		while ((nread = getline(&line_str, &line_sz, fp)) != (-1))
		{
			if (line_str)
			{
				/* split date and msg :
				2020:03:24 10:52:58 Assoc:
					by 00:10:18:00:00:00 on 62:90:4c:2c:25:2b
				2020:03:24 10:53:27 Disassoc:
					by 00:10:18:00:00:00 on 62:90:4c:2c:25:2b
				*/

				// DEBUG("log %-3d len=%d buf:%d :%s",
				//	++linecnt, nread, line_sz, line_str);
				if (entry == NULL)
				{
					entry = log_entry_alloc();
				}

				if (entry && (RET_OK == log_entry_parse(line_str, entry)))
				{
					int newtime = (lastest_entry == NULL) ? 1 :
					(DIFFTIME(entry->timestamp, lastest_entry->timestamp));

					if (newtime >= 0)
					{ /* New log (maybe ?!), process the line */
						int unhandle_log =
							(newtime || ((newtime == 0) && aligned));

						log_entry_release(final_entry);
						final_entry = entry;

						if (unhandle_log)
						{
							//log_entry_dump(entry);
							wbd_log_classify(entry);

							//sta steer monitor
							steer_event_handle(entry);
						}

						/* alignment Multiple event have same timestamp */
						if (newtime == 0 && aligned == 0)
						{
							if (lastest_entry)
							{
								if (!strcmp(entry->raw_str,
									lastest_entry->raw_str))
								{
									aligned = 1;
									DEBUG("ALIGN: raw_str:%s",
										entry->raw_str);
								}
							}
						}

					} else
					{ /* Old log, just Drop it */
#if 0
						if (lastest_entry)
							DEBUG("DIFF:%f", (DIFFTIME(entry->timestamp,
									lastest_entry->timestamp)));
						DEBUG("old drop: raw_str:%s", entry->raw_str);
#endif
						log_entry_release(entry);
					}
					entry = NULL;
				} else
				{
					ERROR("parse fail");
					free(line_str);
				}

				if (entry != NULL)
				{
					free(entry);
					entry = NULL;
				}
			}

			line_str = NULL;
			line_sz = 0;
		}

		if (line_str)
			free(line_str);

		if (final_entry)
		{
			log_entry_release(lastest_entry);
			lastest_entry = log_entry_clone(final_entry);
			log_entry_release(final_entry);
			if (lastest_entry)
				DEBUG("lastest_entry: raw_str:%s", lastest_entry->raw_str);
		}

	} else
	{
		ERROR("CLI FAIL:%s", cli_cmd);
	}

	if (fp != NULL)
		pclose(fp);

	return ret;
}


int wbd_is_multiap_controler(void)
{
	int multiap_mode = 0;
	int ret = RET_FAIL;
	char *mode = NULL;

	mode = nvram_unf_get(WBD_NVRAM_MULTIAP_MODE);

	if (mode)
	{
		multiap_mode = atoi(mode);
		free(mode);
		if (multiap_mode & (MAP_MODE_FLAG_CONTROLLER))
		{
			//This device is a multiAP Controller
			ret = RET_OK;
		}
	}

	DEBUG("%s:%d ret=%d", WBD_NVRAM_MULTIAP_MODE, multiap_mode, ret);

	return ret;
}
