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
 * $Id: cgi_common.h 839319 2024-04-22 14:36:53Z $
 */

#ifndef _COMMON_H_
#define _COMMON_H_

extern char *rfctime(const time_t *timep);
extern char *reltime(unsigned int seconds);
extern char *wan_name(int unit, char *prefix, char *name, int len);
extern char *translate_ssid(char *ssid);

#ifdef __CONFIG_EMF__
extern void get_emf_entry(char *arg, int entry, char *output, int out_buf_size);
extern void get_emf_uffp_entry(char *arg, int entry, char *output, int out_buf_size);
extern void get_emf_rtport_entry(char *arg, int entry, char *output, int out_buf_size);
#endif /* __CONFIG_EMF__ */

extern char *make_wl_prefix(char *prefix, int prefix_size, int mode, char *ifname);

#define WAN_PREFIX(unit, prefix)	snprintf(prefix, sizeof(prefix), "wan%d_", unit)

extern int wl_phytype_get(webs_t wp, int *phytype);
extern int wl_print_chanspec_list(webs_t wp, char *name, char *abbrev, int band, int bw);
#endif /* _COMMON_H_ */
