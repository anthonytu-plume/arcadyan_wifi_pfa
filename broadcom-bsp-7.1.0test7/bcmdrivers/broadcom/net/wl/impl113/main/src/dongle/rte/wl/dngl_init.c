/*
 * Initialization and support routines for self-booting compressed image.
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
 * $Id: dngl_init.c 877842 2026-08-24 10:32:23Z $
 */

#if !defined(ATE_BUILD) && !defined(BCMPCIEDEV)
#error "Bus type undefined"
#endif

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <siutils.h>
#include <hndcpu.h>
#include <bcmdevs.h>
#include <epivers.h>
#include <bcmutils.h>
#include <bcmnvram.h>
#include <hndsoc.h>
#include <sbchipc.h>
#include <hndpmu.h>
#include <dngl_dbg.h>
#include <dngl_bus.h>
#include <hndtcam.h>
#ifdef MSGTRACE
#include <dngl_msgtrace.h>
#endif
#ifdef ATE_BUILD
#include "wl_ate_init.h"
#endif
#ifdef LOGTRACE
#include <dngl_logtrace.h>
#endif
#include <rte_dev.h>
#include <rte_mem.h>
#include <rte_tcam.h>
#include <rte.h>

#include <hnd_boot.h>
#include <hnd_event.h>

#include <dngl_init.h>
#ifdef BCMPCIEDEV
#include <pciedev_rte.h>
#include <dngl_msgbuf.h>
#endif
#include <wl_rte.h>
#include <rte_mmu.h>
#include <rte_cons.h>
#include <bcmstdlib_s.h>
#ifdef SW_PAGING
#include <swpaging.h>
#endif
#ifdef HEAPMT_OFFLOAD
#include <rte_heap.h>
#endif /* HEAPMT_OFFLOAD */

hnd_dev_t *bus_dev = NULL;		/**< contains e.g. pciedev_dev */
hnd_dev_t *net_dev = NULL;		/**< contains e.g. wl_dev */

struct dngl_bus_ops *bus_ops = NULL;	/**< contains e.g. pciedev_bus_ops */
struct dngl_proto_ops *proto_ops = NULL;	/**< contains e.g. msgbuf_proto_ops */

#if defined(BCMPCIEDEV) && defined(BCMPCIEDEV_ENABLED)
static const char busname[] = "PCIE";
#else
static const char BCMATTACHDATA(busname)[] = "UNKNOWN";
#endif

#if defined(BCMMSGBUF)
static const char busproto[] = "MSGBUF";
#elif defined(BCMCDC)
static const char BCMATTACHDATA(busproto)[] = "CDC";
#else
static const char BCMATTACHDATA(busproto)[] = "UNKNOWN";
#endif

#define FWID_LEN		8u
#define FWID_BUF_LEN		FWID_LEN + 1u
#define FWID_OFFSET		8u
#define FWID_SCAN_LIMIT		600u

#ifdef __ARM_ARCH_7A__
extern void *sysmem_regs;
extern uint32 sysmem_rev;
#else
extern void *socram_regs;
extern uint32 socram_rev;
#endif

/** Writes to end of data section, so not to last RAM word */
static void
BCMATTACHFN(get_FWID)(void)
{
	uint8 *tagsrc = (uint8 *)_fw_meta_data;
	uint i;
	char id[FWID_BUF_LEN] = {0};

	/*
	 * FW id is not at a fixed location in a FW tag. The tag is not
	 * NULL terminated. Search for the string "FWID" in the tag.
	 * Limit the search to FWID_SCAN_LIMIT bytes.
	 */
	for (i = 0; i < FWID_SCAN_LIMIT; i++) {
		if (tagsrc[i] != 'F' || tagsrc[i + 1] != 'W' ||
			tagsrc[i + 2] != 'I' || tagsrc[i + 3] != 'D') {
			continue;
		}
		if (!memcpy_s(id, sizeof(id), &tagsrc[i + FWID_OFFSET], FWID_LEN)) {
			gFWID = strtoul(id, NULL, 16);
			break;
		}
	}
}

/* Set dev/bus/proto global pointers */
static void
BCMATTACHFN(sel_dev)(void)
{
	bus_dev = NULL;
	bus_ops = NULL;
	proto_ops = NULL;

#if defined(BCMPCIEDEV)
	if (BCMPCIEDEV_ENAB()) {
		bus_dev = get_pciedev_dev();
		bus_ops = get_pciedev_bus_ops();
		proto_ops = get_msgbuf_proto_ops();
	}

	ASSERT(bus_dev != NULL);
	ASSERT(bus_ops != NULL);
	ASSERT(proto_ops != NULL);
#endif /* BCMPCIEDEV */

	net_dev = get_wl_dev();

	ASSERT(net_dev != NULL);

	hnd_debug_info_bus_dev_set((uint32)bus_dev);
	hnd_debug_info_net_dev_set((uint32)net_dev);
}

static void add_dev(si_t *sih);

#define CLK_MPT(clk)		(((clk) + 50000) / 1000000)
#define CLK_KPT(clk)		((((clk) + 50000) - CLK_MPT(clk) * 1000000) / 100000)

static char BCMATTACHDATA(rstr_banner)[] =
	"\nRTE (%s-%s) %s on BCM%s r%d @ %d.%d/%d.%d/%d.%dMHz\n";

static si_t *
BCMATTACHFN(_c_init)(void)
{
	chipcregs_t *cc;
	si_t *sih;
	osl_t *osh;
	char chn[8];

	/* Basic initialization */
	sih = hnd_init();

	/* clear the watchdog counter which may have been set by the bootrom download code */
	si_watchdog(sih, 0);

	osh = si_osh(sih);

#if defined(__arm__) || defined(__thumb__) || defined(__thumb2__)
	/* TODO: Check flags in the arm's resetlog */
#endif

	if (((cc = si_setcoreidx(sih, SI_CC_IDX)) != NULL) &&
	    (R_REG(osh, &cc->intstatus) & CI_WDRESET)) {
		err("Watchdog reset bit set, clearing");
		W_REG(osh, &cc->intstatus, CI_WDRESET);
	}

	/* Initialize and turn caches on */
	caches_on();

#if defined(EVENT_LOG_COMPILE) && !defined(ATE_BUILD)
#ifdef LOGTRACE
	/* Initialize event log host sender */
	logtrace_init(osh);
#endif /* LOGTRACE */
#endif /* EVENT_LOG_COMPILE  && !ATE_BUILD */

#ifdef MSGTRACE
	/* Initialize message log host sender */
	msgtrace_init(osh);
#endif /* MSGTRACE */

	/* Print the banner */
	printf(rstr_banner,
	       busname, busproto,
	       EPI_VERSION_STR,
	       bcm_chipname(si_chipid(sih), chn, sizeof(chn)), sih->chiprev,
	       CLK_MPT(si_alp_clock(sih)), CLK_KPT(si_alp_clock(sih)),
	       CLK_MPT(si_clock(sih)), CLK_KPT(si_clock(sih)),
	       CLK_MPT(si_cpu_clock(sih)), CLK_KPT(si_cpu_clock(sih)));

	/* Init dev/bus/proto objects global pointers. */
	sel_dev();

	/* Add the PCIE device.  Only one may be defined
	 * at a time, except during a GENROMTBL build where both are
	 * defined to make sure all the symbols are pulled into ROM.
	 */
	add_dev(sih);

#ifdef ATE_BUILD
	/* Perform ATE init */
	wl_ate_init(sih, net_dev);
#endif

#ifdef WIFI_REFLECTOR
	/* Get the interface up */
	wifi_reflector_init(net_dev);
#endif

	return sih;
}

/* add bus/net devices to system */
static void
BCMATTACHFN(add_dev)(si_t *sih)
{
	uint16 id;

#if defined(BCMPCIEDEV)
	if (BCMPCIEDEV_ENAB()) {
		trace("  c_init: add PCIE device\n");
		if (hnd_add_device(sih, bus_dev, PCIE2_CORE_ID, 0x43ff) != BCME_OK) {
			err("fail to add PCIe device!");
			bus_dev = NULL;
		}
	}
#endif /* BCMPCIEDEV */

#ifdef HEAPMT_OFFLOAD
	if ((heapmt_offload_init()) != BCME_OK) {
		printf("HEAPMT HME link failure\n");
	}
#endif /* HEAPMT_OFFLOAD */

#if defined(SW_PAGING) && defined(SW_PAGING_SWAP)
	/* Init SW PAGING SWAP after the HME service in hme_link_pcie_ipc is initialized */
	swp_swapper_init();
	if (!hnd_cons_add_cmd("swap", hnd_cons_swap_dump, NULL)) {
		printf("Error: add command 'swap' failed\n");
	}
#endif /* SW_PAGING && SW_PAGING_SWAP */

#ifndef ATE_BUILD
	/* ATE won't add bus_dev. */
	ASSERT(bus_dev);
#endif /* !ATE_BUILD */

	/* Add the WL device, they are exclusive */
	if ((id = si_d11_devid(sih)) == 0xffff)
		id = BCM4318_D11G_ID;
	trace("add WL device 0x%x", id);
	if (hnd_add_d11device(sih, net_dev, id) != BCME_OK) {
		err("fail to add WL device!");
		net_dev = NULL;
	}

	/* If PCI device is there then open it */
	if (bus_dev != NULL && net_dev != NULL) {
		if (bus_ops->binddev(bus_dev, net_dev,
			si_numd11coreunits(sih)) < 0) {
			err("%s%s device binddev failed", busname, busproto);
		}

#ifndef BCMPCIEDEV
		if (bus_dev->ops->open(bus_dev)) {
			err("%s%s device open failed", busname, busproto);
		}
#endif
	}

	/* Initialize hnd_event */
	if (bus_dev != NULL) {
		hnd_event_init(si_osh(sih), bus_dev);
	}
}

/* Declare a runtime flag with value 0 to trick the compiler
 * to not complain "defined but not used" warning...and also
 * to allow the optimizer to remove any code referenced under
 * 'if (0) {}' only.
 */
BCM_ATTACH_REF_DECL()

static si_t *
BCMRAMFN(c_init)(void)
{
	if (BCM_ATTACH_REF()) {
		return _c_init();
	}
	return NULL;
}

/*
 * Common code for triggering any iovar/ioctl's after firmware initialization.
 * Currently used by reflector
 */
#if defined(WIFI_REFLECTOR)
typedef struct _init_cmds_t {
	uint32	cmd;
	uint32	len;
	char	*data;
	int	value;
} init_cmds_t;

#define MAX_INITCMD_BUFLEN	(32)

static void
BCMATTACHFN(init_cmds_process)(hnd_dev_t *bcmwl, const init_cmds_t *wifi_init_cmds, int count)
{
	int i;
	char buf[MAX_INITCMD_BUFLEN];
	const char *src;
	int idx = 0;

	for (i = 0; i < count; ++i) {
		if ((strlen(wifi_init_cmds[i].data) + sizeof(int) + 1) > MAX_INITCMD_BUFLEN) {
			printf("%s: ignoring cmd idx[%d]\n", __FUNCTION__, i);
			continue;
		}
		src = (char*)&wifi_init_cmds[i].value;
		if (wifi_init_cmds[i].data != NULL) {
			idx = strlen(wifi_init_cmds[i].data);
			memcpy(buf, wifi_init_cmds[i].data, idx);
			buf[idx] = '\0';
		} else
			idx = 0;
		buf[++idx] = src[0];
		buf[++idx] = src[1];
		buf[++idx] = src[2];
		buf[++idx] = src[3];

		bcmwl->ops->ioctl(bcmwl, wifi_init_cmds[i].cmd,
			buf, wifi_init_cmds[i].len, NULL, NULL, FALSE);
	}
}
#endif /* defined(WIFI_REFLECTOR) */

#ifdef WIFI_REFLECTOR
static void
BCMATTACHFN(wifi_reflector_init)(hnd_dev_t *bcmwl)
{
	static const init_cmds_t wifi_init_cmds[] = {
		{WLC_UP, 0x0, NULL, 0x0},
		{WLC_SET_VAR, 0x8, "mpc", 0},
		{WLC_SET_WSEC, 0x4, NULL, 0x0},
		{WLC_LEGACY_LINK_BEHAVIOR, 0x04, NULL, 0x1},
		{WLC_SET_MONITOR, 0x4, NULL, 0x1}
	};
	init_cmds_process(bcmwl, wifi_init_cmds, ARRAYSIZE(wifi_init_cmds));
}
#endif /* WIFI_REFLECTOR */

static void
BCMATTACHFN(pre_reclaim_mem)(si_t *sih)
{
#ifdef BCMTCAM
	hnd_tcam_reclaim();
#endif

#if !defined(WLTEST) && !defined(ATE_BUILD)
	/* After nvram_exit(), NVRAM variables are no longer accessible */
	nvram_exit((void*)sih);
#endif
}

static void
post_reclaim_mem(si_t *sih)
{
	/* empty */
}

static void
BCMRAMFN(reclaim_mem)(si_t *sih)
{
	if (BCM_ATTACH_REF()) {
		pre_reclaim_mem(sih);
		hnd_reclaim();
		post_reclaim_mem(sih);
	}
}

static void
BCMRAMFN(protect_n_free_mem)(void)
{
	if (BCM_ATTACH_REF()) {
#if defined(BCM_MMU_RAM_PROTECT)
		hnd_mmu_enable_protection();
#endif /* BCM_MMU_RAM_PROTECT */
	}
}

/* entry C function from assembly */
/* c_main is non-reclaimable, as it is the one calling hnd_reclaim. */
static si_t *
_c_main(void)
{
	si_t *sih;

	/* Call reclaimable init function */
	sih = c_init();

	/* Upon return from this function all BCMATTACHFN/DATA attributed
	 * sections are reclaimed i.e. memories are reused...
	 */
	reclaim_mem(sih);

#ifdef BCMPCIEDEV
	if (BCMPCIEDEV_ENAB()) {
		if (bus_dev->ops->open(bus_dev)) {
			err("%s%s device open failed", busname, busproto);
		}
	}
#endif

#if defined(BCMMLO) && !defined(MLC_REBIND)
	/* MLO have more functions to reclaim.
	 * Don't turn on protect until all memories are reclaimed.
	 */
	if (hnd_reclaim_size_mlo() > 0) {
		return sih;
	}
#endif /* BCMMLO && ! MLC_REBIND */

	protect_n_free_mem();

	return sih;
}
