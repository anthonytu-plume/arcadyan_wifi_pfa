/*
 * Broadcom Home Gateway Reference Design
 * Web Page Configuration Support Routines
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
 * $Id: cgi_media.c 877483 2026-08-17 17:31:16Z $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <unistd.h>
#include <limits.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <assert.h>
#include <httpd.h>

#include <typedefs.h>
#include <ethernet.h>
#include <bcmparams.h>
#include <bcmconfig.h>
#include <bcmnvram.h>
#include <bcmutils.h>
#include <bcmdevs.h>
#include <shutils.h>
#include <wlif_utils.h>
#include <netconf.h>
#include <nvparse.h>
#include <wlutils.h>
#include <bcmcvar.h>
#include <ezc.h>
#include <opencrypto.h>
#include <time.h>
#include <epivers.h>
#include "router_version.h"
#include <802.11.h>
#include <802.1d.h>
#include <security_ipc.h>
#include <cgi_common.h>

/* Display DFS Reentry parameters */
static int
ej_dfs_reentry_display(int eid, webs_t wp, int argc, char_t **argv)
{
#define NWINS 3
	static struct {
		const char *keyword;
		const char *description;
	} wins[NWINS] = {
		{ "acs_dfsr_immediate", "Immediate Reentry" },
		{ "acs_dfsr_deferred", "Deferred Reentry" },
		{ "acs_dfsr_activity", "Channel Active" }
	};
	static char *table_start =
	"<table border=\"0\" cellpadding=\"0\" cellspacing=\"0\">\n"
	"<tr>"
		"<th width=\"310\""
			" onMouseOver=\"return overlib('DFS Reentry Window parameters', LEFT);\""
			" onMouseOut=\"return nd();\">"
			"DFS Reentry Window Settings&nbsp;&nbsp;"
		"</th>"
		"<td>&nbsp;&nbsp;</td>"
		"<td class=\"label\">Seconds</td>"
		"<td class=\"label\">Threshold</td>"
	"</tr>\n";
	static char *table_entry =
	"<tr>"
		"<th width=\"310\""
			" onMouseOver=\"return overlib('DFS %s window parameters', LEFT);\""
			" onMouseOut=\"return nd();\">"
			"%s:&nbsp;&nbsp;"
		"</th>"
		"<input type=\"hidden\" name=\"wl_%s\" value=\"1\">" /* needed to call validateFn */
		"<td>&nbsp;&nbsp;</td>"
		"<td>"
			"<input name=\"wl_%s_sec\" "
			" onMouseOver=\"return overlib('Window size in seconds', LEFT);\""
			" onMouseOut=\"return nd();\""
			" value=\"%u\" size=\"8\" maxlength=\"8\">"
		"</td>"
		"<td>"
			"<input name=\"wl_%s_thr\" "
			" onMouseOver=\"return overlib('Window threshold value', LEFT);\""
			" onMouseOut=\"return nd();\""
			" value=\"%u\" size=\"8\" maxlength=\"8\">"
		"</td>"
	"</tr>\n";
	static char *table_end = "</table>\n";
	char tmp[NVRAM_BUFSIZE], prefix[16]; /* "wlXXXXXXXXXX_" */
	unsigned sec, thr;
	int i;

	if (!make_wl_prefix(prefix, sizeof(prefix), 0, NULL)) {
		strlcpy(prefix, "wl_", sizeof(prefix));
	}

	websWrite(wp, table_start);

	for (i = 0; i < NWINS; ++i) {
		if (sscanf(nvram_safe_get(strcat_r_s(prefix, wins[i].keyword, tmp, sizeof(tmp))),
			"%u %u", &sec, &thr) != 2) {
			sec = thr = 0;
		}
		websWrite(wp, table_entry, wins[i].description, wins[i].description,
			wins[i].keyword,
			wins[i].keyword, sec,
			wins[i].keyword, thr);
	}
	websWrite(wp, table_end);
	return 0;
}
REG_EJ_HANDLER(dfs_reentry_display);
