/*
 * Copyright (c) 2026 Broadcom Corporation
 * All Rights Reserved
 *
 *<:label-BRCM:2026:proprietary:standard
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 *:>
 *
 * nvramodl_bridge.h - Bridge topology provider abstraction
 *
 * Normalizes bridge topology access behind a single ops table so the
 * special handlers (lan_ifname(s), wl_lan_ipv4addr, lan_wps_oob) don't
 * need to know whether bridge topology comes from Neo BDK's
 * com.broadcom.sys_directory (nvramodl_bridge_sysdir.c) or prplOS's
 * Device.Bridging./NetModel.Intf data model (nvramodl_bridge_prpl.c).
 *
 * Exactly one backend is ever linked into a given libnvramodl.so - the
 * selection is made at build time (Makefile.fullsrc), not at runtime.
 * All bridge indices exposed through this interface are normalized to a
 * 0-based "bi" regardless of how each backend represents them internally
 * (e.g. prplOS maps bi -> Device.Bridging.Bridge.<bi+1>.).
 */

#ifndef __NVRAMODL_BRIDGE_H__
#define __NVRAMODL_BRIDGE_H__

#include <stddef.h>
#include <nvxlate/nvxlate_ret.h>

typedef struct nvramodl_bridge_ops {
    /* 1 if bi is a valid/addressable bridge index for this backend, 0 otherwise. */
    int (*index_valid)(int bi);

    /* Number of bridge instances to iterate in foreach loops. */
    int (*num_instances)(void);

    /* bi -> bridge interface name (e.g. "br0"). */
    NvxlateRet (*query_name)(int bi, char *br_name, size_t size);

    /* bi -> space-separated list of child interface names. */
    NvxlateRet (*query_children)(int bi, char *children, size_t size);

    /* bi -> bridge's IPv4 address. */
    NvxlateRet (*query_ipv4_addr)(int bi, char *ip_addr, size_t size);

    /*
     * Reverse lookup: SSID TR-181 object path (trailing dot, e.g.
     * "Device.WiFi.SSID.3.") -> bridge index it currently belongs to.
     */
    NvxlateRet (*ssid_path_to_bridge_index)(const char *ssid_object_path, int *bi);

    /*
     * Move an interface (by short ifname, e.g. "wl0", as found in the
     * lan*_ifnames space-separated value) into bridge bi, or detach it
     * from its current bridge if bi < 0. May return NVXLATE_NOT_IMPLEMENTED
     * on backends with no live write mechanism.
     */
    NvxlateRet (*set_ssid_bridge_by_ifname)(const char *ifname, int bi);

    /*
     * SSID TR-181 instance numbers (1-based) currently owned by bridge bi.
     * Returns the count written to out_indices (up to max_count), or -1 on
     * error.
     */
    int (*resolve_ssid_indices_for_bridge)(int bi, int *out_indices, int max_count);
} NvramodlBridgeOps;

/*
 * Returns the ops table for whichever backend was compiled in. There is
 * no runtime dispatch here - exactly one of nvramodl_bridge_sysdir.c /
 * nvramodl_bridge_prpl.c is ever linked into a given libnvramodl.so, and
 * that file defines this symbol.
 */
const NvramodlBridgeOps *nvramodl_bridge_get_ops(void);

#endif /* __NVRAMODL_BRIDGE_H__ */
