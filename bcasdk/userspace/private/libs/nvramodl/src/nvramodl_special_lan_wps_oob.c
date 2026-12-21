/*
 * nvramodl_special_lan_wps_oob.c
 *
 * Resolves the set of SSID instances belonging to a bridge through the
 * NvramodlBridgeOps abstraction (nvramodl_bridge.h) - a real UBUS
 * wildcard-instance foreach on Neo BDK, a Bridging-Port LowerLayers scan on
 * prplOS - rather than assuming SSID/AccessPoint instances are densely
 * numbered 1..N, which pwhm's board-driven, possibly sparse instance
 * layout does not guarantee.
 *
 * The AccessPoint instance for a given SSID instance is resolved the same
 * way, via an amxb bracket-filter on AccessPoint.{i}.SSIDReference, rather
 * than assuming AccessPoint.N == SSID.N: pwhm auto-numbers AccessPoint
 * instances independently of (and as a filtered subset of) SSID instances
 * (see wld_defaults/30_wld-defaults-vaps.odl.uc), so the two numbering
 * schemes only coincide by coincidence.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <net/if.h>

#include <nvxlate/nvxlate_nvn.h>

#include "nvramodl_special_lan_wps_oob.h"
#include "nvramodl_bridge.h"
#include "nvramodl_amxb.h"
#include "nvramodl.h"
#include "bcm_ulog.h"

#define WPS_OOB_MAX_SSIDS (NVRAMODL_MAX_RADIOS * NVRAMODL_MAX_VIFS_PER_RADIO)

NvxlateRet nvramodl_special_lan_wps_oob_get(const char *nvname, char *value, size_t size)
{
    int bi, i, n;
    char buf[32] = {0};
    char object_path[NVRAMODL_MAX_TR181_PATH];
    int ssid_indices[WPS_OOB_MAX_SSIDS];
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    if (nvname == NULL || value == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    if (nvxlate_nvn_parse_lan_bridge_index(nvname, "lan", "_wps_oob", &bi) != NVXLATE_OK) {
        bcmuLog_error("Failed to parse bridge index from nvram name: %s", nvname);
        return NVXLATE_INVALID_PARAM;
    }
    if (!ops->index_valid(bi)) {
        bcmuLog_error("Bridge index %d out of bounds (max %d)", bi, ops->num_instances());
        return NVXLATE_INVALID_PARAM;
    }

    n = ops->resolve_ssid_indices_for_bridge(bi, ssid_indices, WPS_OOB_MAX_SSIDS);
    if (n < 0) {
        return NVXLATE_GENERIC_ERROR;
    }

    for (i = 0; i < n; i++) {
        NvxlateRet ret;

        snprintf(object_path, sizeof(object_path),
                 "Device.WiFi.AccessPoint.[SSIDReference=='Device.WiFi.SSID.%d.'].%s",
                 ssid_indices[i], NVRAMODL_AP_WPS_VENDOR_SUBOBJ);
        ret = nvramodl_amxb_get_param(object_path, NVRAMODL_AP_WPS_CONFIG_PARAM, buf, sizeof(buf));
        if (ret == NVXLATE_OK) {
            if (strcmp(buf, "0") == 0) {
                snprintf(value, size, "enabled");
            } else {
                snprintf(value, size, "disabled");
            }
            return NVXLATE_OK;
        }
    }

    return NVXLATE_GENERIC_ERROR;
}

NvxlateRet nvramodl_special_lan_wps_oob_set(const char *nvname, const char *value)
{
    int bi, i, n;
    NvxlateRet ret = NVXLATE_OK;
    char object_path[NVRAMODL_MAX_TR181_PATH];
    int ssid_indices[WPS_OOB_MAX_SSIDS];
    const char *state_val;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    if (nvname == NULL || value == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    if (nvxlate_nvn_parse_lan_bridge_index(nvname, "lan", "_wps_oob", &bi) != NVXLATE_OK) {
        bcmuLog_error("Failed to parse bridge index from nvram name: %s", nvname);
        return NVXLATE_INVALID_PARAM;
    }
    if (!ops->index_valid(bi)) {
        bcmuLog_error("Bridge index %d out of bounds (max %d)", bi, ops->num_instances());
        return NVXLATE_INVALID_PARAM;
    }

    n = ops->resolve_ssid_indices_for_bridge(bi, ssid_indices, WPS_OOB_MAX_SSIDS);
    if (n < 0) {
        return NVXLATE_GENERIC_ERROR;
    }

    state_val = (strcmp(value, "enabled") == 0) ? "0" : "1";

    for (i = 0; i < n; i++) {
        snprintf(object_path, sizeof(object_path),
                 "Device.WiFi.AccessPoint.[SSIDReference=='Device.WiFi.SSID.%d.'].%s",
                 ssid_indices[i], NVRAMODL_AP_WPS_VENDOR_SUBOBJ);
        ret = nvramodl_amxb_set_param(object_path, NVRAMODL_AP_WPS_CONFIG_PARAM, state_val);
        if (ret != NVXLATE_OK) {
            break;
        }
    }

    return ret;
}

NvxlateRet nvramodl_special_lan_wps_oob_foreach(nvxlate_foreach_func cb, void *data)
{
    int bi, n;
    char buf[32] = {0};
    char br_name[NVRAMODL_MAX_IFNAME_LEN] = {0};
    char nvname[128] = {0};
    char value[128] = {0};
    char object_path[NVRAMODL_MAX_TR181_PATH];
    int ssid_indices[WPS_OOB_MAX_SSIDS];
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    if (cb == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    for (bi = 0; bi < ops->num_instances(); bi++) {
        if (ops->query_name(bi, br_name, sizeof(br_name)) != NVXLATE_OK) {
            continue;
        }

        if (if_nametoindex(br_name) == 0) {
            continue;
        }

        if (bi == 0) {
            snprintf(nvname, sizeof(nvname), "lan_wps_oob");
        } else {
            snprintf(nvname, sizeof(nvname), "lan%d_wps_oob", bi);
        }

        n = ops->resolve_ssid_indices_for_bridge(bi, ssid_indices, WPS_OOB_MAX_SSIDS);
        if (n > 0) {
            NvxlateRet ret;

            snprintf(object_path, sizeof(object_path),
                     "Device.WiFi.AccessPoint.[SSIDReference=='Device.WiFi.SSID.%d.'].%s",
                     ssid_indices[0], NVRAMODL_AP_WPS_VENDOR_SUBOBJ);
            ret = nvramodl_amxb_get_param(object_path, NVRAMODL_AP_WPS_CONFIG_PARAM,
                                          buf, sizeof(buf));
            if (ret == NVXLATE_OK) {
                if (strcmp(buf, "0") == 0) {
                    snprintf(value, sizeof(value), "enabled");
                } else {
                    snprintf(value, sizeof(value), "disabled");
                }
            } else {
                value[0] = '\0';
            }
        } else {
            value[0] = '\0';
        }

        cb(nvname, value, data);
    }

    return NVXLATE_OK;
}
