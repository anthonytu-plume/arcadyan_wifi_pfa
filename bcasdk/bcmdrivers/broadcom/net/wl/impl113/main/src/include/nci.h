/*
 * NCI (non-coherent interconnect) helpers for Booker-based chips.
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
 * $Id: $
 */

#ifndef _NCI_H
#define _NCI_H

#include <siutils.h>

#ifdef SOCI_NCI_BUS

struct nci_info;

/* Lifecycle */
void nci_uninit(void *nci);
uint nci_scan(si_t *sih);
void* nci_init(si_t *sih, chipcregs_t *cc, uint bustype);

/* Core selection */
volatile void* nci_setcore(si_t *sih, uint coreid, uint coreunit);
volatile void* nci_setcoreidx(const si_t *sih, uint coreidx);
volatile void* nci_setcoreidx_wrap(const si_t *sih, uint coreidx, uint wrapper_idx);
uint nci_findcoreidx(const si_t *sih, uint coreid, uint coreunit);
uint nci_numcoreunits(const si_t *sih, uint coreid);

/* Core register access */
volatile uint32* nci_corereg_addr(si_t *sih, uint coreidx, uint regoff);
uint nci_corereg(const si_t *sih, uint coreidx, uint regoff, uint mask, uint val);

/* Core identity / revision */
uint nci_corerev_minor(const si_t *sih);
uint nci_corerev(const si_t *sih);
uint nci_corevendor(const si_t *sih);
uint32 nci_coreid(const si_t *sih, uint coreidx);
uint nci_get_wrap_reg(const si_t *sih, uint32 offset, uint32 mask, uint32 val);

/* Reset */
void nci_core_reset(si_t *sih, uint32 bits, uint32 resetbits);
void nci_core_disable(si_t *sih, uint32 bits);
bool nci_iscoreup(const si_t *sih);

/* Address space (APB/AXI slave ports for current core) */
uint32 nci_addrspace(const si_t *sih, uint spidx, uint baidx);
uint32 nci_addrspacesize(const si_t *sih, uint spidx, uint baidx);
int nci_numaddrspaces(const si_t *sih);

/* Flags / interrupt routing */
uint nci_flag(si_t *sih);
uint nci_flag_alt(const si_t *sih);
void nci_setint(const si_t *sih, int siflag);

/* Core control / status flags */
uint32 nci_core_cflags(const si_t *sih, uint32 mask, uint32 val);
void nci_core_cflags_wo(const si_t *sih, uint32 mask, uint32 val);
uint32 nci_core_sflags(const si_t *sih, uint32 mask, uint32 val);

/* Slave ports */
uint nci_num_slaveports(const si_t *sih, uint coreidx);

#if defined(BCMDBG) || defined(BCMDBG_PHYDUMP)
struct bcmstrbuf;
void nci_dumpregs(const si_t *sih, struct bcmstrbuf *b);
#endif
#if defined(BCMDBG)
void nci_view(si_t *sih, bool verbose);
void nci_viewall(si_t *sih, bool verbose);
void nci_dump_erom(si_t *sih, struct bcmstrbuf *b, uint page);
#endif

/* Wrappers / AXI / backplane timeout */
uint32 _nci_get_nth_wrapper(const si_t *sih, int32 wrap_pos, bool master);
#define nci_get_nth_wrapper(a, b) _nci_get_nth_wrapper(a, b, TRUE)
#define nci_get_nth_slave_wrapper(a, b) _nci_get_nth_wrapper(a, b, FALSE)
uint32 nci_get_axi_addr(const si_t *sih, uint32 *size, uint32 baidx);
uint32 nci_get_core_baaddr(const si_t *sih, uint32 *size, int32 baidx);
uint32 nci_clear_backplane_to(si_t *sih);
uint32 nci_clear_backplane_to_per_core(si_t *sih, uint coreid, uint coreunit);
void nci_wrapper_get_last_error(const si_t *sih, uint32 *error_status, uint32 *core, uint32 *lo,
	uint32 *hi, uint32 *id);
uint32 nci_get_axi_timeout_reg(void);
void nci_update_backplane_timeouts(const si_t *sih, bool enable, uint32 idm_timeout_value,
	uint32 cid);
bool nci_is_backplane_logs_enabled(void);
uint32 nci_get_curmap(const si_t *sih, struct nci_info *nci, uint coreidx);

#endif /* SOCI_NCI_BUS */
#endif /* _NCI_H */
