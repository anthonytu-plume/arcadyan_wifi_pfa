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
 * $Id$
 */

/*
 * This code is intended for debug only and should be removed from production images.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <unistd.h>
#include <bcmstdlib_s.h>
#include <bcmnvram.h>
#include <wlioctl_utils.h>
#include <shutils.h>
#include <bcmutils.h>
#include "cgi_charts.h"

#ifndef IFNAMSIZ
#define IFNAMSIZ			16
#endif /* IFNAMSIZ */

#ifndef WLC_IOCTL_MAXLEN
#define WLC_IOCTL_MAXLEN		8192
#endif	/* WLC_IOCTL_MAXLEN */

#define CHARTS_URL_DELIM		"?=&"
#define BUF_SIZE_MIN			128
#define BUF_SIZE_MAX			512
#define OUTPUT_BUF_SIZE			65536

/* Request ids */
typedef enum charts_req_args_id {
	UNKNOWN,
	CMD,
} charts_req_args_id_t;

/* Request ids and request name mapping */
typedef struct charts_req_args {
	charts_req_args_id_t id;	/* ID of the request argument */
	char *req_name;				/* Name of the argument */
} charts_req_args_t;

/* Request ids and name array */
static charts_req_args_t charts_req_args_list[] = {
	{UNKNOWN, "unknown"},
	{CMD, "cmd"},
};

/* List of commands allowed to be executed using popen() */
static char* allowed_cmds[] = {
	"dhd",
	"dhdctl",
	"wl",
	"wlctl",
	"bs",
	"ifconfig",
	"cat"
};

/* Replaces URL escape sequences with their corresponding characters. */
static void
unescape_url(char *url)
{
	char *p = url;
	int i = 0;

	if (url == NULL) {
		return;
	}

	while (*p != '\0') {
		if ((*p == '%') && (*(p + 1) == '3') && (*(p + 2) == 'A')) {
			url[i] = ':';
			p += 3;
		} else if ((*p == '%') && (*(p + 1) == '2') && (*(p + 2) == '0')) {
			url[i] = ' ';
			p += 3;
		} else {
			url[i] = *p;
			p++;
		}
		i++;
	}
	url[i] = '\0';
}

/* Validates the given command (returning TRUE if valid):
 *   - only allows known commands
 *   - doesn't allow pipe, redirect and sequential commands
 */
static bool
validate_cmd(char *cmd)
{
	int i;

	// No empty commands.
	if (strlen(cmd) == 0) {
		return FALSE;
	}
	/* Disallow pipe. */
	if (strchr(cmd, '|') != NULL) {
		return FALSE;
	}
	/* Disallow redirection. */
	if (strchr(cmd, '>') != NULL || strchr(cmd, '<') != NULL) {
		return FALSE;
	}
	/* Disallow sequential commands. */
	if (strchr(cmd, ';') != NULL || strchr(cmd, '\n') != NULL ||
		strstr(cmd, "&&") != NULL || strstr(cmd, "||") != NULL) {
		return FALSE;
	}
	/* Disallow command substitution / subshells. */
	if (strchr(cmd, '$') != NULL || strchr(cmd, '`') != NULL ||
		strchr(cmd, '(') != NULL || strchr(cmd, ')') != NULL) {
		return FALSE;
	}
	/* Only allow known commands. */
	for (i = 0; i < (int)(sizeof(allowed_cmds) / sizeof(allowed_cmds[0])); i++) {
		if (strncmp(cmd, allowed_cmds[i], strlen(allowed_cmds[i])) == 0) {
			return TRUE;
		}
	}

	return FALSE;
}

/* Gets the stdout from the specified command split into lines
 * in JSON format into output_buf. Replaces double quotes
 * with single quotes. */
static void
get_cmd_stdout(char *cmd, char* output_buf, size_t output_buf_len)
{
	char line[BUF_SIZE_MAX] = {0};
	FILE *fs = NULL;
	bool first_line = TRUE;

	fs = popen(cmd, "r");
	if (fs == NULL) {
		snprintf(output_buf, output_buf_len, "{\"error\":\"Cannot run command\"}");
		return;
	}

	snprintf(output_buf, output_buf_len, "{\"cmd\":\"%s\",", cmd);
	strlcat_s(output_buf, "\"stdoutLines\":[", output_buf_len);

	while (fgets(line, sizeof(line), fs)) {
		size_t line_length = strlen(line);
		char *s = line;

		// Sanitize JSON output:
		// - replace all double quotes with single quotes
		// - replace all tabs (not allowed in JSON strings) with spaces
		// - remove the (hopefully only) trailing newline
		while (s < line + line_length) {
			if (*s == '"') {
				*s = '\'';
			} else if (*s == '\t') {
				*s = ' ';
			} else if (*s == '\n') {
				*s = '\0';
			}
			s++;
		}
		line_length = strlen(line);

		// Ensure enough space for a comma, a pair of quotes, the line and the closing JSON.
		if (strlen(output_buf) + line_length + 5 < output_buf_len) {
			if (!first_line) {
				strlcat_s(output_buf, ",", output_buf_len);
			}
			strlcat_s(output_buf, "\"", output_buf_len);
			strlcat_s(output_buf, line, output_buf_len);
			strlcat_s(output_buf, "\"", output_buf_len);
			first_line = FALSE;
		} else {
			break;
		}
	}

	strlcat_s(output_buf, "]}", output_buf_len);

	pclose(fs);
}

/* GET method handler */
void
do_charts_get(char *url, FILE *stream)
{
	char charts_url[BUF_SIZE_MIN];
	char *pch = NULL, *saveptr = NULL, *cmd = NULL;
	int idx;
	charts_req_args_id_t id = UNKNOWN;
	static char output_buf[OUTPUT_BUF_SIZE] = {0};

	if (url == NULL) {
		return;
	}

	/* Parse url to get request ID and command. */
	strlcpy(charts_url, url, sizeof(charts_url));

	pch = strtok_r(charts_url, CHARTS_URL_DELIM, &saveptr);
	while (pch != NULL) {
		for (idx = 0;
			idx < (sizeof(charts_req_args_list) / sizeof(charts_req_args_t));
			idx++) {
			if (!strncmp(pch, charts_req_args_list[idx].req_name,
					strlen(charts_req_args_list[idx].req_name))) {
				id = charts_req_args_list[idx].id;
				break;
			}
		}

		if (id == CMD) {
			pch = strtok_r(NULL, CHARTS_URL_DELIM, &saveptr);
			if (pch) {
				cmd = pch;
			} else {
				break;
			}
		}

		pch = strtok_r(NULL, CHARTS_URL_DELIM, &saveptr);
	}

	if (cmd) {
		unescape_url(cmd);
		if (validate_cmd(cmd)) {
			get_cmd_stdout(cmd, output_buf, sizeof(output_buf));
		} else {
			snprintf(output_buf, sizeof(output_buf), "{\"error\":\"Invalid command\"}");
		}
	} else {
		snprintf(output_buf, sizeof(output_buf), "{\"error\":\"Missing command\"}");
	}

	fputs(output_buf, stream);
}
