#!/bin/bash

# fill in wif releated features which may neeeded, this is a hook to PROFILE being build
declare -A FEATURE_CONFIG_MAP
FEATURE_CONFIG_MAP["BRCM_DRIVER_WIRELESS"]="BRCM_WIFI_SUPPORT"
FEATURE_CONFIG_MAP["BUILD_RDK_ONEWIFI"]="RDKB_ONE_WIFI"
FEATURE_CONFIG_MAP["BUILD_BCM_WLMLO"]="WLMLO_ENABLED"

function get_rdk_relnum() {
    unset RDKB_VERSION_NUM
    local REPO_DIR=""
    if [ -d ".repo" ]; then
        REPO_DIR=".repo"
    elif [ -d "../.repo" ]; then
        REPO_DIR="../.repo"
    fi

    if [ -n "$REPO_DIR" ]; then
        local MANIFEST_DIR="$REPO_DIR/manifests"
        local MANIFEST_FILE="$REPO_DIR/manifest.xml"

        # Extract full raw branch string from remote tracking branch, XML manifest, or tag
        local RAW_BRANCH=""
        RAW_BRANCH=$(git -C "$MANIFEST_DIR" rev-parse --abbrev-ref --symbolic-full-name '@{u}' 2>/dev/null | sed 's#^[^/]*/##')
        if [[ -z "$RAW_BRANCH" ]]; then
            RAW_BRANCH=$(grep -oP 'revision="\K[^"]+' "$MANIFEST_FILE" 2>/dev/null | head -n1)
        fi
        if [[ -z "$RAW_BRANCH" ]]; then
            RAW_BRANCH=$(git -C "$MANIFEST_DIR" describe --tags --exact-match 2>/dev/null)
        fi

        # Extract strictly the 4-digit year + 'q' + 1-digit quarter pattern (e.g., 2026q2)
        local PARSED_VER=$(echo "$RAW_BRANCH" | grep -oP '\d{4}q\d')

        # Only export RDKB_VERSION_NUM if not empty
        if [[ -n "$PARSED_VER" ]]; then
            export RDKB_VERSION_NUM="ver-$PARSED_VER"
            echo "--> RDKB_VERSION_NUM exported: $RDKB_VERSION_NUM"
        else
            echo "--> Warning: Could not detect release quarter pattern (e.g. 2026q2)."
        fi
    else
        echo "--> Warning: No .repo directory found."
    fi
}

function rdkb_setup_wifi() {
    get_rdk_relnum
    #disable hal-wifi-generic all the time
    if [[ $BRCM_WIFI_SUPPORT == 'y' ]]; then
        rdk_conf_write "WLIMPL_PATH"      "${rdk_profile_confs[0]}"
        wlimpl_dir="${rdk_profile_confs[0]}"
        # Full-source SDK: WiFi source is present (emf_linux.c), so any prebuilt/ objects
        # are stale and must be removed to force a fresh compile from source.
        # Consumer SDK (BCASDK_CONSUMER=1): ships wl.o/hnd.o/emf.o/igs.o as prebuilt objects
        # that the kernel build LINKS (it does not compile WiFi from source), yet still
        # carries inert emf_linux.c.  Deleting prebuilt/ there breaks the kernel build
        # ("No rule to make target .../wl/linux/prebuilt/wl.o"), so skip it in consumer mode.
        if [[ "${BCASDK_CONSUMER}" != "1" && -f ${wlimpl_dir}/main/components/router/emf/emf/emf_linux.c ]]; then
            find ${wlimpl_dir}/main/components/router/emf -type d -name prebuilt |xargs rm -rf
        fi
        rdk_conf_write "WIFI_SOURCE_VER" "$(rdk_get_wifi_ver ${rdk_profile_confs[0]})"
        if [[ -d ${BCASDK_ROOT}/userspace/private/apps/wlan/rdk/meta-wifi ]]; then
            rdk_conf_add 'BBLAYERS =+ "${RDKROOT}/meta-rdk-broadcom-bca-soc/meta-wifi"' conf/bblayers.conf "-${BRCM_WIFI_SUPPORT}"
            rdk_conf_add 'BBLAYERS += "${BCASDK_ROOT}/userspace/private/apps/wlan/rdk/meta-wifi"' conf/bblayers.conf
            rdk_conf_write "BCRM_METAWIFI"  "${BCASDK_ROOT}/userspace/private/apps/wlan/rdk/meta-wifi"
        fi
        if [[ -f ${rdk_profile_confs[0]}/version.wlan ]]; then
            wifi_version_number=$(cat ${rdk_profile_confs[0]}/version.wlan)
            rdk_conf_add "BRCM_WIFI_DRIVER_VER=\"${wifi_version_number}\""
        fi
    else
        rdk_conf_add 'WIFI_AGENT = " "' conf/bblayers.conf
    fi
    #to exclude this recipe from the build
    rdk_conf_add 'BBMASK += "ccsp-hotspot-kmod"'
    #to cancel the dependency of other packgaes on this recipe
    rdk_conf_write "RDEPENDS_packagegroup-rdk-ccsp-broadband_remove"  "ccsp-hotspot ccsp-hotspot-kmod"
    #remove hostapd from rdk build, using bca hostapd
    rdk_conf_write "RDEPENDS_packagegroup-rdk-oss-broadband_remove"   "hostapd"
    #don't need the meta-rtlwifi layer
    sed -in 's/^BBLAYERS.*meta-rtlwifi.*$//' conf/bblayers.conf

    # handle ONEWIFI
    if [[ ${RDKB_ONE_WIFI} == "y" ]]; then
        echo "onewifi enabled"
        rdk_conf_add 'DISTRO_FEATURES:append = " OneWifi HOSTAPD_2_11 halVersion3"'
        rdk_conf_add 'DISTRO_FEATURES:append = " onewifi_integration CONFIG_IEEE80211BE"'
        rdk_conf_add 'BBMASK += "hal-wifi-cfg80211"'
        rdk_conf_add 'OVERRIDES .= ":onewifi"'
        rdk_conf_add 'IMAGE_INSTALL:remove = "wireless-regdb"'
        rdk_conf_add 'DISTRO_FEATURES:append_broadband = " CONFIG_DRIVER_BRCM"'
    else
        echo "onewifi not enabled"
        rdk_conf_add 'BBMASK += "meta-rdk-broadband/recipes-ccsp/hal/rdk_wifi_hal.bb"' conf/bblayers.conf
        rdk_conf_add 'RDEPENDS_packagegroup-rdk-ccsp-broadband_remove = "rdk-wifi-hal"'
        rdk_conf_add 'BBMASK += "meta-rdk-broadband/recipes-ccsp/ccsp/ccsp-one-wifi.bb"' conf/bblayers.conf
    fi

    if [[ ${WLMLO_ENABLED} == "y" ]]; then
        rdk_conf_add 'OVERRIDES .= ":wlmlo"'
        rdk_conf_add 'DISTRO_FEATURES:append = " WLMLO_ENABLED"'
    fi

    if [[ $_ENABLE_GDB_ -eq 1 ]]; then
        rdk_conf_write "WIFI_AGENT_DEBUG" "y"
    fi
    rdk_conf_add 'PREFERRED_PROVIDER_iw = "bcm-userspace"'

    if [[ -n "$RDKB_VERSION_NUM" ]]; then
        rdk_conf_add "OVERRIDES .= \":$RDKB_VERSION_NUM\""
    fi

}
