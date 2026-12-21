/*
 * wlhal_fdt module internal interface.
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
 */
#include <linux/libfdt_env.h>
#include <linux/libfdt.h>
#include <bas_wlhal_fdt.h>
#include <net/netlink.h>
#include <bas_wlhal_dbg.h>

const char bas_wlhal_tag_request[] = "hal_request";
const char bas_wlhal_tag_response[] = "hal_response";
const char bas_wlhal_tag_return[] = "return_code";
const char bas_wlhal_tag_function[] = "function";
const char bas_wlhal_tag_group_id[] = "group_id";
const char bas_wlhal_tag_process_id[] = "process_id";
const char bas_wlhal_tag_request_id[] = "request_id";
const char bas_wlhal_tag_wlan_hwidx[] = "wlan_hwidx";
const char bas_wlhal_tag_wlan_iface[] = "wlan_iface";

extern int fdt_subnode_offset(const void *fdt, int parentoffset, const char *name);
extern const void* fdt_getprop(const void *fdt, int nodeoffset, const char *name, int *lenp);
extern int fdt_add_subnode(void *fdt, int parentoffset, const char *name);
extern int fdt_create_empty_tree(void *buf, int bufsize);
extern int fdt_subnode_offset(const void *fdt, int parentoffset, const char *name);
extern int fdt_pack(void *fdt);

uint32_t
bas_wlhal_fdt_getprop32(void *dtb, int node, const char *name)
{
	uint32_t *p32 = NULL;

	p32 = (uint32_t *)fdt_getprop(dtb, node, name, NULL);
	return ((p32 == NULL) ? 0 : fdt32_to_cpu(*p32));
}

uint64_t
bas_wlhal_fdt_getprop64(void *dtb, int node, const char *name)
{
	uint64_t *p64 = NULL;

	p64 = (uint64_t *)fdt_getprop(dtb, node, name, NULL);
	return ((p64 == NULL) ? 0 : fdt64_to_cpu(*p64));
}

bool
bas_wlhal_fdt_priv_is_printable_string(const void *data, uint32_t len)
{
	const char *s = data;
	const char *ss, *se;

	/* zero length is not */
	if (len == 0) {
		return 0;
	}

	/* must terminate with zero */
	if (s[len - 1] != '\0') {
		return 0;
	}

	se = s + len;

	while (s < se) {
		ss = s;
		while (s < se && *s && bcm_isprint((unsigned char)*s))
			s++;

		/* not zero, or not done yet */
		if (*s != '\0' || s == ss) {
			return 0;
		}

		s++;
	}

	return 1;
}

void
bas_wlhal_fdt_priv_print_data(const char *data, uint32_t len)
{
	int i;
	const char *p = data;

	/* no data, don't print */
	if (len == 0) {
		return;
	}

	if (bas_wlhal_fdt_priv_is_printable_string(data, len)) {
		BAS_WLHAL_PRINT((" = \"%s\"",(const char *)data));
	} else if ((len % 4) == 0) {
		BAS_WLHAL_PRINT((" = <"));
		for (i = 0; i < len; i += 4) {
			BAS_WLHAL_PRINT(("0x%08x%s", fdt32_to_cpu(BAS_WLHAL_GET_CELL(p)),
				i < (len - 4) ? " " : ""));
		}
		BAS_WLHAL_PRINT((">"));
	} else {
		BAS_WLHAL_PRINT((" = ["));
		for (i = 0; i < len; i++) {
			BAS_WLHAL_PRINT(("%02x%s",*p++, i < len - 1 ? " " : ""));
		}
		BAS_WLHAL_PRINT(("]"));
	}
}

void
bas_wlhal_fdt_dump(void *blob)
{
	struct fdt_header *bph = blob;
	uint32_t off_mem_rsvmap = fdt32_to_cpu(bph->off_mem_rsvmap);
	uint32_t off_dt = fdt32_to_cpu(bph->off_dt_struct);
	uint32_t off_str = fdt32_to_cpu(bph->off_dt_strings);
	struct fdt_reserve_entry *p_rsvmap =
	    (struct fdt_reserve_entry *)((char *)blob + off_mem_rsvmap);
	const char *p_struct = (const char *)blob + off_dt;
	const char *p_strings = (const char *)blob + off_str;
	uint32_t version = fdt32_to_cpu(bph->version);
	uint32_t totalsize = fdt32_to_cpu(bph->totalsize);
	uint32_t tag;
	const char *p, *s, *t;
	int depth, sz, shift;
	int i;
	uint64_t addr, size;

	depth = 0;
	shift = 4;

	BAS_WLHAL_PRINT(("/dts-v1/;\n"));
	BAS_WLHAL_PRINT(("// magic:\t\t0x%x\n", fdt32_to_cpu(bph->magic)));
	BAS_WLHAL_PRINT(("// totalsize:\t\t0x%x (%d)\n", totalsize, totalsize));
	BAS_WLHAL_PRINT(("// off_dt_struct:\t0x%x\n", off_dt));
	BAS_WLHAL_PRINT(("// off_dt_strings:\t0x%x\n", off_str));
	BAS_WLHAL_PRINT(("// off_mem_rsvmap:\t0x%x\n", off_mem_rsvmap));
	BAS_WLHAL_PRINT(("// version:\t\t%d\n", version));
	BAS_WLHAL_PRINT(("// last_comp_version:\t%d\n",
		fdt32_to_cpu(bph->last_comp_version)));
	if (version >= 2) {
		BAS_WLHAL_PRINT(("// boot_cpuid_phys:\t0x%x\n",
			fdt32_to_cpu(bph->boot_cpuid_phys)));
	}

	if (version >= 3) {
		BAS_WLHAL_PRINT(("// size_dt_strings:\t0x%x\n",
			fdt32_to_cpu(bph->size_dt_strings)));
	}
	if (version >= 17) {
		BAS_WLHAL_PRINT(("// size_dt_struct:\t0x%x\n",
			fdt32_to_cpu(bph->size_dt_struct)));
	}
	BAS_WLHAL_PRINT(("\n"));

	for (i = 0;; i++) {
		addr = fdt64_to_cpu(p_rsvmap[i].address);
		size = fdt64_to_cpu(p_rsvmap[i].size);
		if (addr == 0 && size == 0) {
			break;
		}

		BAS_WLHAL_PRINT(("/memreserve/ %llx %llx;\n",
			(unsigned long long)addr,(unsigned long long)size));
	}

	p = p_struct;
	while ((tag = fdt32_to_cpu(BAS_WLHAL_GET_CELL(p))) != FDT_END) {

		/* BAS_WLHAL_PRINT(("tag: 0x%08x (%p)\n", tag, (void *)(p - p_struct))); */

		if (tag == FDT_BEGIN_NODE) {
			s = p;
			p = BAS_WLHAL_PALIGN(p + strlen(s) + 1, 4);

			if (*s == '\0')
				s = "/";

			BAS_WLHAL_PRINT(("%*s%s {\n", depth * shift, "", s));

			depth++;
			continue;
		}

		if (tag == FDT_END_NODE) {
			depth--;

			BAS_WLHAL_PRINT(("%*s};\n", depth * shift, ""));
			continue;
		}

		if (tag == FDT_NOP) {
			BAS_WLHAL_PRINT(("%*s// [NOP]\n", depth * shift, ""));
			continue;
		}

		if (tag != FDT_PROP) {
			BAS_WLHAL_PRINT(("%*s ** Unknown tag 0x%08x\n", depth * shift, "", tag));
			break;
		}
		sz = fdt32_to_cpu(BAS_WLHAL_GET_CELL(p));
		s = p_strings + fdt32_to_cpu(BAS_WLHAL_GET_CELL(p));
		if (version < 16 && sz >= 8)
			p = BAS_WLHAL_PALIGN(p, 8);
		t = p;

		p = BAS_WLHAL_PALIGN(p + sz, 4);

		BAS_WLHAL_PRINT(("%*s%s", depth * shift, "", s));
		bas_wlhal_fdt_priv_print_data(t, sz);
		BAS_WLHAL_PRINT((";\n"));
	}
}
