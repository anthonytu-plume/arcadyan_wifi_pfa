/** \file bcm_cmd.h
 *
 * Command handlers support.
 *
 * See https://confluence.broadcom.net/display/WLAN/Command+handlers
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
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: bcm_cmd.h 866704 2026-01-22 10:33:52Z $
 */

#ifndef _bcm_cmd_h_
#define _bcm_cmd_h_

#include <typedefs.h>
#include <bcmutils.h>

/*

Suggested syntax notation guide:

	command <required_value> [optional_value]
		required_arg:<value> [optional_arg:<value>]
		[optional_choice_a|optional_choice_b]
		{required_choice_x|required_choice_y}

Legend:

<value> - Required parameter, substitute your value
[item]	- Optional parameter
{a|b}	- Required choice between alternatives
[a|b]	- Optional choice between alternatives
|	- "OR" separator for mutually exclusive options

*/

typedef struct cmd_info cmd_info_t;

/* Command handler callback function signature */
typedef int (*cmd_handler_fn_t)(void *context, uint argc, char **argv, struct bcmstrbuf *buf);

int  bcm_cmd_init(osl_t *osh);
void bcm_cmd_deinit(osl_t *osh);
int  bcm_cmd_add_handler(osl_t *osh, const char *name, cmd_handler_fn_t handler_fn, void *context);
int  bcm_cmd_execute(osl_t *osh, const char *name, uint argc, char **argv, struct bcmstrbuf *buf);
int  bcm_cmd_handle_iovar(osl_t *osh, uint32 actionid, void *arg, uint alen, uint vsize);

/* Command argument helper functions */
void bcm_cmd_dump_options(int argc, char *argv[]);
bool bcm_cmd_is_arg(int argc, char *argv[], uint index, const char *name);
bool bcm_cmd_has_option(int argc, char *argv[], const char *option, uint *value);
bool bcm_cmd_has_option_str(int argc, char *argv[], const char *option, const char **value);
bool bcm_cmd_has_option_u64(int argc, char *argv[], const char *option, uint64 *value);
bool bcm_cmd_has_option_ex(const char *option, char *args, uint *value);
bool bcm_cmd_is_cry_for_help(int argc, char *argv[], bool check_all_args, bool help_on_no_args);
int  bcm_cmd_tokenize_zsv(char *buffer, uint length, char **argv, uint *argc, uint num,
	uint *consumed);
void bcm_cmd_paging_footer(uint page, uint page_count, const char *description,
	struct bcmstrbuf *buf);

#endif /* _bcm_cmd_h_ */
