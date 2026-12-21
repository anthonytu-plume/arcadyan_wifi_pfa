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
 * nvramodl_bridge_prpl.c - prplOS bridge backend (TR-181 Bridging + NetModel)
 *
 * Bracket-filter search paths against the live prplOS datamodel, replacing
 * the legacy com.broadcom.sys_directory queries (which have no backend in
 * prplOS). "bi" (the legacy nvram bridge index) maps positionally onto
 * Bridging.Bridge instance order: bi -> Bridging.Bridge.<bi+1>.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <amxc/amxc.h>

#include "nvramodl_bridge.h"
#include "nvramodl_amxb.h"
#include "nvramodl.h"
#include "nvramodl_helper.h"
#include "bcm_ulog.h"

#define BRIDGING_BRIDGE_PORT_MGMT_FMT    "Device.Bridging.Bridge.%d.Port.[ManagementPort==1]."
#define BRIDGING_BRIDGE_PORT_NONMGMT_FMT "Device.Bridging.Bridge.%d.Port.[ManagementPort==0 && Enable==true]."
#define NETMODEL_INTF_BY_NAME_FMT        "NetModel.Intf.[Name=='%s']."

static int prpl_index_valid(int bi)
{
    return bi >= 0 && bi < NVRAMODL_MAX_WIFI_BRIDGES;
}

/*
 * Deliberately not cached: unlike Radio/SSID/AccessPoint counts, bridge
 * topology can change at runtime, and nvramodl reads are meant to always
 * be live.
 */
static int prpl_num_bridge_instances(void)
{
    amxc_var_t result;
    NvxlateRet ret;
    unsigned int count = 0;

    ret = nvramodl_amxb_get_object("Device.Bridging.", 0, &result);
    if (ret == NVXLATE_OK) {
        amxc_var_t *obj_data = GETP_ARG(&result, "0");
        amxc_var_t *count_var;

        if (obj_data) {
            obj_data = GET_ARG(obj_data, "Bridging.");
        }

        count_var = (obj_data != NULL) ? GET_ARG(obj_data, "BridgeNumberOfEntries") : NULL;
        if (count_var != NULL) {
            count = amxc_var_dyncast(uint32_t, count_var);
        } else {
            bcmuLog_error("Failed to get Bridging.BridgeNumberOfEntries");
        }
        amxc_var_clean(&result);
    } else {
        bcmuLog_error("Failed to get Bridging object");
    }

    bcmuLog_debug("Got %u bridge instances", count);
    return (int)count;
}

static NvxlateRet prpl_query_bridge_name(int bi, char *br_name, size_t size)
{
    char path[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t result;
    amxc_var_t *obj_data;
    amxc_var_t *port_data;
    amxc_var_t *name_var;
    char *str_out;
    NvxlateRet ret;

    /*
     * Short-circuit before issuing a UBUS probe for a bridge index beyond
     * what actually exists on this board -- callers routinely ask about the
     * full legacy lan%d_* range (0..NVRAMODL_MAX_WIFI_BRIDGES-1), most of
     * which don't correspond to a real Bridging.Bridge instance.
     */
    if (bi >= prpl_num_bridge_instances()) {
        return NVXLATE_NOT_FOUND;
    }

    snprintf(path, sizeof(path), BRIDGING_BRIDGE_PORT_MGMT_FMT, bi + 1);

    ret = nvramodl_amxb_get_object(path, 0, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: No management port found for bi=%d", __FUNCTION__, bi);
        return NVXLATE_NOT_FOUND;
    }

    obj_data = GETP_ARG(&result, "0");
    port_data = (obj_data != NULL) ? amxc_var_get_first(obj_data) : NULL;
    if (port_data == NULL) {
        bcmuLog_debug("%s: No bridge instance for bi=%d", __FUNCTION__, bi);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    name_var = GET_ARG(port_data, "Name");
    str_out = (name_var != NULL) ? amxc_var_dyncast(cstring_t, name_var) : NULL;
    if (str_out == NULL || str_out[0] == '\0') {
        free(str_out);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    snprintf(br_name, size, "%s", str_out);
    free(str_out);
    ret = NVXLATE_OK;

out:
    amxc_var_clean(&result);
    return ret;
}

/*
 * Appends the string field `field` of every instance in a get_object()
 * result to `children` (space-separated), tracking the write offset in
 * `*used`. Shared by the eth (Bridging.Bridge.Port "Name") and pwhm-owner
 * wifi (WiFi.AccessPoint "Alias") accumulation below.
 */
static void prpl_append_ifnames_from_result(amxc_var_t *result, const char *field,
                                             char *children, size_t size, size_t *used)
{
    amxc_var_t *obj_data = GETP_ARG(result, "0");

    if (obj_data == NULL) {
        return;
    }

    amxc_var_for_each(item_data, obj_data) {
        amxc_var_t *name_var = GET_ARG(item_data, field);
        char *str_out = (name_var != NULL) ? amxc_var_dyncast(cstring_t, name_var) : NULL;

        if (str_out == NULL || str_out[0] == '\0') {
            free(str_out);
            continue;
        }

        if (*used < size) {
            int n = snprintf(children + *used, size - *used, "%s%s",
                              (*used > 0) ? " " : "", str_out);
            if (n > 0) {
                *used += (size_t)n;
            }
        }
        free(str_out);
    }
}

/*
 * Get a bridge's IPv4 address via NetModel's luckyAddrAddress RPC, traversing
 * up from the bridge's own netdev to whichever Device.IP.Interface carries
 * the address -- regardless of how many interface-stack layers sit between
 * them (a direct Bridging.Port -> IP.Interface.LowerLayers filter match
 * would silently find nothing if there's an intermediate layer, e.g. VLAN).
 */
static NvxlateRet prpl_query_ipv4_addr(int bi, char *ip_addr, size_t size)
{
    char br_name[NVRAMODL_MAX_IFNAME_LEN];
    char nm_path[NVRAMODL_MAX_TR181_PATH];
    char intf_obj[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t result;
    amxc_var_t args;
    amxc_var_t *obj_data;
    amxc_var_t *first;
    const char *resolved_path;
    amxc_var_t *addr_var;
    char *str_out;
    NvxlateRet ret;

    if (ip_addr == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = prpl_query_bridge_name(bi, br_name, sizeof(br_name));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    /* Step 1: resolve the bridge's netdev name to its NetModel.Intf instance. */
    snprintf(nm_path, sizeof(nm_path), NETMODEL_INTF_BY_NAME_FMT, br_name);

    ret = nvramodl_amxb_get_object(nm_path, 0, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: No NetModel.Intf found for bridge %s", __FUNCTION__, br_name);
        return NVXLATE_NOT_FOUND;
    }

    obj_data = GETP_ARG(&result, "0");
    first = (obj_data != NULL) ? amxc_var_get_first(obj_data) : NULL;
    resolved_path = (first != NULL) ? amxc_var_key(first) : NULL;
    if (resolved_path == NULL) {
        bcmuLog_debug("%s: No NetModel.Intf instance for bridge %s", __FUNCTION__, br_name);
        amxc_var_clean(&result);
        return NVXLATE_NOT_FOUND;
    }
    snprintf(intf_obj, sizeof(intf_obj), "%s", resolved_path);
    amxc_var_clean(&result);

    /* Step 2: call luckyAddrAddress(flag="ipv4", traverse="up") on that Intf. */
    amxc_var_init(&args);
    amxc_var_init(&result);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &args, "flag", "ipv4");
    amxc_var_add_key(cstring_t, &args, "traverse", "up");

    ret = nvramodl_amxb_ubus_call(intf_obj, "luckyAddrAddress", &args, &result);
    amxc_var_clean(&args);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: luckyAddrAddress failed for %s", __FUNCTION__, intf_obj);
        amxc_var_clean(&result);
        return ret;
    }

    /* Tolerate either a bare scalar reply or one wrapped in a single-key htable. */
    addr_var = GETP_ARG(&result, "0");
    str_out = (addr_var != NULL) ? amxc_var_dyncast(cstring_t, addr_var) : NULL;
    if ((str_out == NULL || str_out[0] == '\0') && addr_var != NULL) {
        free(str_out);
        first = amxc_var_get_first(addr_var);
        str_out = (first != NULL) ? amxc_var_dyncast(cstring_t, first) : NULL;
    }
    amxc_var_clean(&result);

    if (str_out == NULL || str_out[0] == '\0') {
        free(str_out);
        return NVXLATE_NOT_FOUND;
    }

    snprintf(ip_addr, size, "%s", str_out);
    bcmuLog_debug("%s: got ipv4 addr %s for bridge %s", __FUNCTION__, str_out, br_name);
    free(str_out);
    return NVXLATE_OK;
}

/*=============================================================================
 * WiFi Datamodel Owner-Specific Bridge Operations
 *============================================================================*/

#ifdef NVRAMODL_DATAMODEL_OWNER_TR181WIFI

/*
 * Query child interfaces joined to bridge index bi under TR-181 WiFi.
 * On tr181-wifi, wireless interfaces are registered directly under
 * Bridging.Bridge.<bi+1>.Port.[ManagementPort==0] as LowerLayers.
 */
static NvxlateRet prpl_query_bridge_children(int bi, char *children, size_t size)
{
    char path[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t result;
    NvxlateRet ret;
    size_t used = 0;

    children[0] = '\0';

    if (bi >= prpl_num_bridge_instances()) {
        return NVXLATE_OK;
    }

    snprintf(path, sizeof(path), BRIDGING_BRIDGE_PORT_NONMGMT_FMT, bi + 1);

    ret = nvramodl_amxb_get_object(path, 0, &result);
    if (ret == NVXLATE_OK) {
        prpl_append_ifnames_from_result(&result, "Name", children, size, &used);
        amxc_var_clean(&result);
    }

    return NVXLATE_OK;
}

/*
 * Reverse-lookup: which bridge's Port currently references this SSID?
 * Bridging.Bridge.Port.LowerLayers values are stored without the trailing
 * dot (e.g. "Device.WiFi.SSID.1"), unlike normal TR-181 object paths.
 */
static NvxlateRet prpl_ssid_path_to_bridge_index(const char *ssid_object_path, int *bi)
{
    char ssid_path[NVRAMODL_MAX_TR181_PATH];
    char filter_path[NVRAMODL_MAX_TR181_PATH + 64];
    amxc_var_t result;
    amxc_var_t *obj_data;
    amxc_var_t *first;
    const char *resolved_port_path;
    size_t len;
    NvxlateRet ret;

    if (ssid_object_path == NULL || bi == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    snprintf(ssid_path, sizeof(ssid_path), "%s", ssid_object_path);
    len = strlen(ssid_path);
    if (len > 0 && ssid_path[len - 1] == '.') {
        ssid_path[len - 1] = '\0';
    }

    snprintf(filter_path, sizeof(filter_path),
             "Device.Bridging.Bridge.*.Port.[LowerLayers=='%s'].", ssid_path);

    ret = nvramodl_amxb_get_object(filter_path, 0, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("No bridge Port references SSID %s", ssid_path);
        return NVXLATE_NOT_FOUND;
    }

    obj_data = GETP_ARG(&result, "0");
    first = (obj_data != NULL) ? amxc_var_get_first(obj_data) : NULL;
    resolved_port_path = (first != NULL) ? amxc_var_key(first) : NULL;
    if (resolved_port_path != NULL) {
        int bridge_inst = nvramodl_instance_extract_number(
            "Device.Bridging.Bridge.{i}", resolved_port_path);
        if (bridge_inst < 0) {
            bridge_inst = nvramodl_instance_extract_number(
                "Bridging.Bridge.{i}", resolved_port_path);
        }
        if (bridge_inst > 0) {
            *bi = bridge_inst - 1;
            amxc_var_clean(&result);
            return NVXLATE_OK;
        }
    }

    bcmuLog_debug("No bridge Port references SSID %s", ssid_path);
    amxc_var_clean(&result);
    return NVXLATE_NOT_FOUND;
}

/*
 * Sets X_BROADCOM_COM_WlBrIndex on the SSID instance matching ifname - that
 * is nvramodl's entire responsibility here (see
 * docs/internalDocs/neobdk/wifi_component/nvramodl_lan_ifnames_special_handler.md
 * §2.6). tr181-wifi's own dm:object-changed handling on WlBrIndex
 * (handle_ssid_wlbrindex_changed() in wifi_ssid.c) reconciles the actual
 * Bridging.Bridge.Port membership from there - no sys_directory/wlssk relay
 * is needed on prplOS, since Bridging.Bridge.Port *is* the live bridge
 * config here (unlike Neo BDK's sys_directory, which only mirrors a
 * separately-managed ssk bridge and needs that relay hop).
 *
 * bi < 0 means "detach from any bridge", matching this ops table's own
 * documented contract (nvramodl_bridge.h) - tr181-wifi's WlBrIndex==-1
 * convention lines up with that directly, no translation needed.
 */
static NvxlateRet prpl_set_ssid_bridge_by_ifname(const char *ifname, int bi)
{
    char search_path[NVRAMODL_MAX_TR181_PATH];
    char br_str[16];
    NvxlateRet ret;

    if (ifname == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    snprintf(search_path, sizeof(search_path),
             "Device.WiFi.SSID.[Name=='%s'].", ifname);
    snprintf(br_str, sizeof(br_str), "%d", bi);

    bcmuLog_notice("%s: Setting WlBrIndex=%s on %s",
                  __FUNCTION__, br_str, search_path);

    ret = nvramodl_amxb_set_param(search_path,
                                  "X_BROADCOM_COM_WlBrIndex", br_str);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: No SSID instance found for %s (ret=%d)",
                     __FUNCTION__, ifname, ret);
    }
    return ret;
}

/*
 * Resolve which WiFi SSID instance numbers (1-based, matching
 * Device.WiFi.SSID.<n>) currently belong to bridge index bi, by looking at
 * bridge <bi+1>'s non-management Ports and picking out the ones whose
 * LowerLayers references a WiFi SSID.
 */
static int prpl_resolve_ssid_indices_for_bridge(int bi, int *out_indices, int max_count)
{
    char path[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t *obj_data;
    amxc_var_t result;
    NvxlateRet ret;
    int count = 0;

    if (out_indices == NULL || max_count <= 0) {
        return -1;
    }

    if (bi >= prpl_num_bridge_instances()) {
        return 0;
    }

    snprintf(path, sizeof(path), BRIDGING_BRIDGE_PORT_NONMGMT_FMT, bi + 1);
    ret = nvramodl_amxb_get_object(path, 0, &result);
    if (ret != NVXLATE_OK) {
        return 0;
    }

    obj_data = GETP_ARG(&result, "0");
    if (obj_data != NULL) {
        amxc_var_for_each(port_data, obj_data) {
            int instance_number;
            amxc_var_t *name_var = GET_ARG(port_data, "LowerLayers");
            char *str_out = (name_var != NULL) ? amxc_var_dyncast(cstring_t, name_var) : NULL;

            if (str_out == NULL || str_out[0] == '\0') {
                free(str_out);
                continue;
            }

            if (sscanf(str_out, "Device.WiFi.SSID.%d", &instance_number) == 1) {
                if (count < max_count) {
                    out_indices[count++] = instance_number;
                }
            }
            free(str_out);
        }
    }
    amxc_var_clean(&result);

    return count;
}

#else /* NVRAMODL_DATAMODEL_OWNER_PWHM */

/*
 * Query child interfaces joined to bridge index bi under PWHM (wld + mod-whm-brcm).
 * pwhm never populates Bridging.Bridge.Port for wireless interfaces --
 * board data explicitly skips them when building defaults (see
 * 00_bridging_defaults.odl.uc, commit 3a4a10b18) and nothing in
 * tr181-bridging discovers live kernel bridge state dynamically.
 * The real source of truth on this owner is Device.WiFi.AccessPoint.{i}.BridgeInterface.
 * We accumulate Ethernet interfaces from Bridging.Bridge.Port and wireless
 * interfaces from WiFi.AccessPoint.[BridgeInterface=='<br_name>'].Alias.
 */
static NvxlateRet prpl_query_bridge_children(int bi, char *children, size_t size)
{
    char path[NVRAMODL_MAX_TR181_PATH];
    char br_name[NVRAMODL_MAX_IFNAME_LEN];
    amxc_var_t result;
    NvxlateRet ret;
    size_t used = 0;

    children[0] = '\0';

    if (bi >= prpl_num_bridge_instances()) {
        return NVXLATE_OK;
    }

    snprintf(path, sizeof(path), BRIDGING_BRIDGE_PORT_NONMGMT_FMT, bi + 1);

    ret = nvramodl_amxb_get_object(path, 0, &result);
    if (ret == NVXLATE_OK) {
        prpl_append_ifnames_from_result(&result, "Name", children, size, &used);
        amxc_var_clean(&result);
    }

    if (prpl_query_bridge_name(bi, br_name, sizeof(br_name)) == NVXLATE_OK) {
        char ap_path[NVRAMODL_MAX_TR181_PATH];
        amxc_var_t ap_result;

        snprintf(ap_path, sizeof(ap_path),
                 "Device.WiFi.AccessPoint.[BridgeInterface=='%s'].", br_name);

        if (nvramodl_amxb_get_object(ap_path, 0, &ap_result) == NVXLATE_OK) {
            prpl_append_ifnames_from_result(&ap_result, "Alias", children, size, &used);
            amxc_var_clean(&ap_result);
        }
    }

    return NVXLATE_OK;
}

/*
 * On PWHM, wireless interfaces are not registered under Bridging.Bridge.Port.
 * Instead, query WiFi.AccessPoint.[SSIDReference=='<ssid_path>.'].BridgeInterface.
 * With the resulting bridge interface name (e.g. "br-lan"), query
 * Bridging.Bridge.*.Port.[Name=='<br_name>']. (or fallback to Bridge.[Alias=='<br_name>'].)
 * and extract the bridge instance number via nvramodl_instance_extract_number().
 */
static NvxlateRet prpl_ssid_path_to_bridge_index(const char *ssid_object_path, int *bi)
{
    char ssid_path[NVRAMODL_MAX_TR181_PATH];
    char ap_filter[NVRAMODL_MAX_TR181_PATH * 2];
    amxc_var_t ap_res;
    size_t len;
    NvxlateRet ret = NVXLATE_NOT_FOUND;

    if (ssid_object_path == NULL || bi == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    snprintf(ssid_path, sizeof(ssid_path), "%s", ssid_object_path);
    len = strlen(ssid_path);
    if (len > 0 && ssid_path[len - 1] == '.') {
        ssid_path[len - 1] = '\0';
    }

    amxc_var_init(&ap_res);
    snprintf(ap_filter, sizeof(ap_filter),
             "Device.WiFi.AccessPoint.[SSIDReference=='%s.'].", ssid_path);
    if (nvramodl_amxb_get_object(ap_filter, 0, &ap_res) == NVXLATE_OK) {
        amxc_var_t *ap_obj_data = GETP_ARG(&ap_res, "0");
        amxc_var_t *ap_first = (ap_obj_data != NULL) ? amxc_var_get_first(ap_obj_data) : NULL;
        if (ap_first != NULL) {
            amxc_var_t *br_intf_var = GET_ARG(ap_first, "BridgeInterface");
            char *br_name = (br_intf_var != NULL) ? amxc_var_dyncast(cstring_t, br_intf_var) : NULL;
            if (br_name != NULL && br_name[0] != '\0') {
                char br_filter[NVRAMODL_MAX_TR181_PATH * 2];
                amxc_var_t br_res;
                amxc_var_t *br_obj_data;
                amxc_var_t *br_first;
                const char *resolved_path;

                amxc_var_init(&br_res);
                /*
                 * In TR-181 Bridging, the Linux network device name (e.g. "br-lan")
                 * is the Name parameter of the bridge's management Port.
                 */
                snprintf(br_filter, sizeof(br_filter),
                         "Device.Bridging.Bridge.*.Port.[Name=='%s'].", br_name);

                if (nvramodl_amxb_get_object(br_filter, 0, &br_res) != NVXLATE_OK) {
                    /* Fallback in case BridgeInterface was configured with Bridge Alias */
                    snprintf(br_filter, sizeof(br_filter),
                             "Device.Bridging.Bridge.[Alias=='%s'].", br_name);
                    nvramodl_amxb_get_object(br_filter, 0, &br_res);
                }

                br_obj_data = GETP_ARG(&br_res, "0");
                br_first = (br_obj_data != NULL) ? amxc_var_get_first(br_obj_data) : NULL;
                resolved_path = (br_first != NULL) ? amxc_var_key(br_first) : NULL;
                if (resolved_path != NULL) {
                    int bridge_inst = nvramodl_instance_extract_number(
                        "Device.Bridging.Bridge.{i}", resolved_path);
                    if (bridge_inst < 0) {
                        bridge_inst = nvramodl_instance_extract_number(
                            "Bridging.Bridge.{i}", resolved_path);
                    }
                    if (bridge_inst > 0) {
                        *bi = bridge_inst - 1;
                        ret = NVXLATE_OK;
                    }
                }
                amxc_var_clean(&br_res);
            }

            if (br_name != NULL) {
                free(br_name);
            }
        }
        amxc_var_clean(&ap_res);
    }
    return ret;
}

/*
 * pwhm's SSID object has no WlBrIndex-equivalent config-intent param (see
 * schema/pwhm/nvram_odl_mapping_SSID.json) - the equivalent on this owner is
 * Device.WiFi.AccessPoint.{i}.BridgeInterface (wld_accesspoint.odl). Writing
 * it invokes pwhm core's s_setBridgeInterface_pwf(), which regenerates the
 * VAP's hostapd config with a "bridge=<name>" line (or omits it when empty,
 * for detach) - hostapd itself performs the actual kernel bridge join, not
 * nvramodl or mod-whm-brcm.
 *
 * bi < 0 means "detach from any bridge", matching this ops table's own
 * documented contract (nvramodl_bridge.h) - an empty BridgeInterface string
 * is pwhm's native representation of that, no translation needed.
 */
static NvxlateRet prpl_set_ssid_bridge_by_ifname(const char *ifname, int bi)
{
    char search_path[NVRAMODL_MAX_TR181_PATH];
    char br_name[NVRAMODL_MAX_IFNAME_LEN] = "";
    NvxlateRet ret;

    if (ifname == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    if (bi >= 0) {
        ret = prpl_query_bridge_name(bi, br_name, sizeof(br_name));
        if (ret != NVXLATE_OK) {
            bcmuLog_debug("%s: No bridge found for bi=%d (ret=%d)",
                         __FUNCTION__, bi, ret);
            return ret;
        }
    }

    snprintf(search_path, sizeof(search_path),
             "Device.WiFi.AccessPoint.[Alias=='%s'].", ifname);

    bcmuLog_notice("%s: Setting BridgeInterface=%s on %s",
                  __FUNCTION__, br_name, search_path);

    ret = nvramodl_amxb_set_param(search_path, "BridgeInterface", br_name);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: No AccessPoint instance found for %s (ret=%d)",
                     __FUNCTION__, ifname, ret);
    }
    return ret;
}

/*
 * On PWHM, wireless interfaces are not registered under Bridging.Bridge.Port.
 * Instead, query AccessPoint.[BridgeInterface=='<br_name>']. and read SSIDReference.
 */
static int prpl_resolve_ssid_indices_for_bridge(int bi, int *out_indices, int max_count)
{
    char br_name[NVRAMODL_MAX_IFNAME_LEN];
    char ap_path[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t ap_result;
    int count = 0;

    if (out_indices == NULL || max_count <= 0) {
        return -1;
    }

    if (bi >= prpl_num_bridge_instances()) {
        return 0;
    }

    if (prpl_query_bridge_name(bi, br_name, sizeof(br_name)) != NVXLATE_OK) {
        return 0;
    }

    snprintf(ap_path, sizeof(ap_path),
             "Device.WiFi.AccessPoint.[BridgeInterface=='%s'].", br_name);
    if (nvramodl_amxb_get_object(ap_path, 0, &ap_result) == NVXLATE_OK) {
        amxc_var_t *ap_obj_data = GETP_ARG(&ap_result, "0");
        if (ap_obj_data != NULL) {
            amxc_var_for_each(ap_item, ap_obj_data) {
                int instance_number;
                amxc_var_t *ssid_ref_var = GET_ARG(ap_item, "SSIDReference");
                char *ssid_ref = (ssid_ref_var != NULL) ? amxc_var_dyncast(cstring_t, ssid_ref_var) : NULL;

                if (ssid_ref == NULL || ssid_ref[0] == '\0') {
                    free(ssid_ref);
                    continue;
                }

                if (sscanf(ssid_ref, "Device.WiFi.SSID.%d", &instance_number) == 1) {
                    if (count < max_count) {
                        out_indices[count++] = instance_number;
                    }
                }
                free(ssid_ref);
            }
        }
        amxc_var_clean(&ap_result);
    }

    return count;
}

#endif /* NVRAMODL_DATAMODEL_OWNER_TR181WIFI */

static const NvramodlBridgeOps s_prpl_ops = {
    .index_valid = prpl_index_valid,
    .num_instances = prpl_num_bridge_instances,
    .query_name = prpl_query_bridge_name,
    .query_children = prpl_query_bridge_children,
    .query_ipv4_addr = prpl_query_ipv4_addr,
    .ssid_path_to_bridge_index = prpl_ssid_path_to_bridge_index,
    .set_ssid_bridge_by_ifname = prpl_set_ssid_bridge_by_ifname,
    .resolve_ssid_indices_for_bridge = prpl_resolve_ssid_indices_for_bridge,
};

const NvramodlBridgeOps *nvramodl_bridge_get_ops(void)
{
    return &s_prpl_ops;
}
