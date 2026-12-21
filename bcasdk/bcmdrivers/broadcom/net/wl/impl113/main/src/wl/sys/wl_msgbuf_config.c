/*
 * WL_MSGBUF datapath selection (nvram "wl_msgbuf_config")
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
 * $Id: wl_msgbuf_config.c 880204 2026-10-08 09:30:25Z $
 */
#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmdevs.h>
#include <wl_dbg.h>
#include <bcmnvram.h>
#include <wl_linux.h>
#include <wl_msgbuf_config.h>
#if defined(WL_MLO) && defined(MLO_IPC)
#include <mlo_ipc.h>
#endif /* WL_MLO && MLO_IPC */

static const char BCMATTACHDATA(rstr_wl_msgbuf_config)[] = "wl_msgbuf_config";

/*
 * Default nvram "wl_msgbuf_config" value: each device decides its own NPO
 * config (see wl_msgbuf_config_for_device() below). No per-SOC exceptions.
 */
#define WL_MSGBUF_CONFIG_DEFAULT	"device"

typedef bool (*wl_msgbuf_devid_match_fn_t)(uint16 dev_id);

static bool
BCMATTACHFN(wl_msgbuf_match_6719)(uint16 dev_id)
{
	return BCM6719_DEVICE(dev_id) ? TRUE : FALSE;
} /* wl_msgbuf_match_6719 */

static bool
BCMATTACHFN(wl_msgbuf_match_6721)(uint16 dev_id)
{
	return BCM6721_DEVICE(dev_id) ? TRUE : FALSE;
} /* wl_msgbuf_match_6721 */

static bool
BCMATTACHFN(wl_msgbuf_match_embedded_11bn)(uint16 dev_id)
{
	/* 6776 and 6775 devices - all variants */
	return EMBEDDED_11BN_CORE_DEVICE(dev_id);
} /* wl_msgbuf_match_embedded_11bn */

/*
 * Per-device-id "wl_msgbuf_config" resolution for the "device" setting.
 * Defaults to "none"; only devices matched by a row's predicate enable the
 * WL_MSGBUF/NPO datapath by default.
 */
static const struct {
	wl_msgbuf_devid_match_fn_t match;
	const char *cfg;
} BCMATTACHDATA(wl_msgbuf_config_device_table)[] = {
	{ wl_msgbuf_match_6719,	"all" }, /* 6719 (+ 6714 variant) */
	{ wl_msgbuf_match_6721,	"all" }, /* 67192 / 6721 (+ 6724 variant) */
	{ wl_msgbuf_match_embedded_11bn, "all" }, /* EMBEDDED 11bn devices 6776/6775 */
};

static const char *
BCMATTACHFN(wl_msgbuf_config_for_device)(uint16 dev_id)
{
	uint i;

	for (i = 0; i < ARRAYSIZE(wl_msgbuf_config_device_table); i++) {
		if (wl_msgbuf_config_device_table[i].match(dev_id)) {
			return wl_msgbuf_config_device_table[i].cfg;
		}
	}

	return "none";
} /* wl_msgbuf_config_for_device */

/*
 * Computes the bitmap of ap_units that should run on the WL_MSGBUF datapath
 * per the nvram "wl_msgbuf_config" selection (without the chip cap applied).
 * Bit N is set iff ap_unit N is selected. Up to PCIE_IPC_AP_UNIT_MAX or 32
 * ap_units are supported, whichever is smaller.
 */
static uint32
BCMATTACHFN(wl_msgbuf_select_bm)(uint16 dev_id)
{
	const char *cfg = getvar(NULL, rstr_wl_msgbuf_config);
	uint32 bm = 0;

	if ((cfg == NULL) || (*cfg == '\0')) {
		cfg = WL_MSGBUF_CONFIG_DEFAULT;
	}

	if (!strcmp(cfg, "device")) {
		cfg = wl_msgbuf_config_for_device(dev_id);

#if defined(CONFIG_BCM96846)
		if (wl_msgbuf_match_6721(dev_id)) {
			cfg = "custom:2";
			/*
			 * Runner uses 'dhd_rnr_offload_override' to determine which radio
			 * to offload. If not set, Runner defaults to offloading wl0 for
			 * 68460 (which only supports one offload). This causes a crash
			 * because we configure wl1 (custom:2) as MSGBUF here. To prevent
			 * this mismatch, we must explicitly set the NVRAM variable
			 * 'dhd_rnr_offload_override' to 2 (wl1) so Runner and the WLAN
			 * driver are synchronized.
			 *
			 * Note: With this, no explicit NVRAM configurations are required
			 * from userspace. Once the 68460 cleanly supports both offloads,
			 * we will rework this logic.
			 */
			printf("%s: 68460 detected 67192, Configure wl1 5G as MSGBUF "
			       "and set dhd_rnr_offload_override=2\n", __FUNCTION__);
			nvram_set("dhd_rnr_offload_override", "2");
		} else {
			cfg = "none";
		}
#endif /* CONFIG_BCM96846 */
	}

	if (!strcmp(cfg, "none")) {
		return 0;
	}

	if (!strcmp(cfg, "all")) {
		/* Every ap_unit selected; capping happens later. */
		return ~(uint32)0;
	}

	if (!strcmp(cfg, "map")) {
#if defined(WL_MLO) && defined(MLO_IPC)
		if (mlo_ipc_sys_gp != NULL) {
			uint8 map_unit = mlo_ipc_get_ap_unit_default_map();
			if (map_unit < 32u) {
				bm = (uint32)1 << map_unit;
			}
		}
#endif /* WL_MLO && MLO_IPC */
		return bm;
	}

	if (!strncmp(cfg, "custom:", 7)) {
		const char *mask_str = cfg + 7;
		unsigned long mask;
		char *endp = NULL;

		mask = bcm_strtoul(mask_str, &endp, 0);
		if (endp != mask_str) {
			/* Valid number - use only bits 0-7 for units 0-7 */
			bm = (uint32)(mask & 0xFF);
		}
		return bm;
	}

	WL_ERROR(("%s: unrecognized wl_msgbuf_config=\"%s\", defaulting to \"none\"\n",
		__FUNCTION__, cfg));
	return 0;
} /* wl_msgbuf_select_bm */

/*
 * In NIC builds, two datapaths can coexist:
 *   - the classic PKTFWD-based datapath, and
 *   - the WL_MSGBUF-based datapath (offloaded TX/RX rings, with NPO
 *     and xxSPC engines).
 *
 * The set of radios that run on the WL_MSGBUF datapath is selected by the
 * nvram variable "wl_msgbuf_config" and capped by a chip-specific maximum.
 * The nvram parsing is intentionally cheap and deterministic so that it can
 * be evaluated very early in wl_attach() (before wl_msgbuf_attach()).
 */
static uint
BCMATTACHFN(wl_msgbuf_max_offload_radios)(void)
{
#if defined(CONFIG_BCM96766) || defined(CONFIG_BCM96846)
	return 1u;
#elif defined(CONFIG_BCM96765)
	return 2u;
#else
	return 3u;
#endif /* CONFIG_BCM96766 / CONFIG_BCM96765 */
} /* wl_msgbuf_max_offload_radios */

/*
 * Per-radio WL_MSGBUF datapath gating.
 *
 * In NIC builds where WL_MSGBUF is compiled in alongside the classic
 * (PKTFWD-based) datapath, each radio independently picks one of the two
 * datapaths. The choice is driven by the nvram variable "wl_msgbuf_config":
 *   - "device"         : each device decides its own default (default; see
 *                        wl_msgbuf_config_for_device())
 *   - "all"            : all radios use WL_MSGBUF
 *   - "none"           : no radio uses WL_MSGBUF
 *   - "map"            : only the radio that is the MLO MAP uses WL_MSGBUF
 *   - "custom:7"       : bitmask for ap_units 0-7 (bit N = unit N uses WL_MSGBUF)
 *
 * The total number of WL_MSGBUF-enabled radios is also capped by the chip
 * (see wl_msgbuf_max_offload_radios()): a 96766 chip allows 1, a 96765
 * allows 2, others allow 3. When the nvram selection exceeds this cap,
 * ap_units are assigned slots in ascending order (0, 1, 2, ...); units that
 * don't fit within the chip's cap fall back to the classic datapath.
 *
 * These helpers are called from wl_attach() before wl_msgbuf_attach() to
 * decide whether to attach the WL_MSGBUF (and consequently NPO/HWSPC)
 * datapath for a given radio. They are also safe to call from any context
 * once the NVRAM is initialized.
 */
bool
BCMATTACHFN(wl_msgbuf_datapath_enab)(wl_info_t *wl)
{
	uint32 select_bm;
	uint max_offload;
	uint slot;
	uint u;
	uint unit = wl->unit;
	static uint first_nic_unit = ~0u; /* Track the first NIC radio unit */

#if defined(BCMQT) && !defined(HWSPC_SOUP_BUILD)
	if (wl->bcm_bustype == PCI_BUS) {
		ASSERT(wl->pcie_dev);
		if (BCM6721_CHIP(wl->dev_id) && (wl->pcie_dev->revision == 2)) {
			/* 6721C0 Enable only for slice1 (5g) */
			return (OSL_SLICE(wl->osh) == 1) ? TRUE : FALSE;
		}
	}
#endif /* BCMQT && !HWSPC_SOUP_BUILD */

	if (unit >= 32u) {
		return FALSE;
	}

	if (first_nic_unit == ~0u) {
		first_nic_unit = unit;
	}

	select_bm = wl_msgbuf_select_bm(wl->dev_id);
	if ((select_bm & ((uint32)1 << unit)) == 0) {
		return FALSE;
	}

	max_offload = wl_msgbuf_max_offload_radios();
	if (max_offload == 0) {
		return FALSE;
	}

	/* Reduce available slots by the number of DHD radios that came before */
	if (max_offload > first_nic_unit) {
		max_offload -= first_nic_unit;
	} else {
		max_offload = 0;
	}

	/* Count how many selected units come before this unit.
	 * Units are assigned slots in ascending order (0, 1, 2, ...).
	 * Slot counting is relative to the first NIC unit.
	 */
	slot = 0;
	for (u = first_nic_unit; u < unit; u++) {
		if (select_bm & ((uint32)1 << u)) {
			slot++;
		}
	}

	return (slot < max_offload);
} /* wl_msgbuf_datapath_enab */
