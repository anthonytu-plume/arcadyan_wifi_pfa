# meta-plume override for the upstream rdkcentral/OneWifi recipe.
#
# Source policy: build directly off rdkcentral/OneWifi (no
# plume-design fork). Every Plume change is carried as a quilt patch
# in this layer's files/ folder, named CORE-<id>-<slug>.patch so each
# patch is uniquely tied to a single tracked feature/bug.
#
# To refresh the patch set (e.g. after rebasing onto a newer upstream
# develop tip), regenerate each patch from its source commit with:
#
#     git format-patch -1 --no-signature --no-stat --keep-subject \
#         <sha> -o meta-plume/recipes-ccsp/ccsp/files/
#
# and rename the emitted file to CORE-<id>-<slug>.patch.

# Look in this layer's files/ folder for the patches listed in SRC_URI.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Switch the upstream OneWifi clone from the base recipe's main branch
# to develop, where the Plume patches under files/ were authored. The
# URL stays on the external rdkcentral/OneWifi.git -- we never point
# at any internal mirror.
SRC_URI:remove  = "git://github.com/rdkcentral/OneWifi.git;protocol=https;branch=main;name=OneWifi"
SRC_URI        += "git://github.com/rdkcentral/OneWifi.git;protocol=https;branch=develop;name=OneWifi"

# Pin the OneWifi source to a specific develop-branch SHA. Bump this
# only when intentionally moving the OneWifi baseline; verify each
# patch under files/ still applies (do_patch / quilt) before merging.
# Verified: all 4 patches apply cleanly via `git am --3way` on this SHA.
SRCREV_OneWifi = "882cddf69f5dd1f501de1dd5102625544960cb28"

# Plume patches carried on top of rdkcentral/OneWifi. One patch per
# tracked CORE activity. Patches are applied in SRC_URI order.
SRC_URI += " \
    file://CORE-1194-easymesh-onboarding-using-wps-pbc.patch \
    file://CORE-1836-em-wps-fh-hack-wpa2-personal-disable-mlo.patch \
    file://CORE-1648-controller-initiated-steering-using-rbus.patch \
    file://CORE-1183-implement-onewifi-gaps-ap-sta-metrics.patch \
    file://CORE-2062-onewifi-scanresult-bus-name-and-schema.patch \
    file://CORE-2520-derive-client-snr.patch \
    file://CORE-2520-add-associateddevice-noise.patch \
    file://CORE-2520-add-associateddevice-associationtime.patch \
    file://CORE-732-onewifi-backhaul-optimisation.patch \
    file://CORE-2240-onewifi-ap-metrics-heap-overflow.patch \
    file://CORE-2241-onewifi-idle-cpu-and-memory.patch \
    file://CORE-2489-onewifi-bsta-disallow-policy.patch \
    file://CORE-2599-onewifi-fix-ssid-stats.patch \
    file://CORE-2490-onewifi-hitless.patch \
    file://CORE-2355-repeat-extender-wps-onboarding.patch \
    file://CORE-2850-onewifi-dedicated-onboarding-vaps.patch \
    file://CORE-2850-onewifi-onboarding-subdoc-decode.patch \
    file://CORE-2850-onewifi-keep-wps-state-on-stale-disconnect.patch \
    file://CORE-2942-onewifi-network-ssid-schema.patch \
    file://CORE-2942-onewifi-ext-switch-radio-to-bh-channel-before-connect.patch \
    file://CORE-3027-client-disassoc-stats-event.patch \
    file://CORE-3027-onewifi-de-schema-backhaul-stats-client-assoc-event.patch \
    "

# Temporary upstream-hotfix: rdkcentral/OneWifi commit a0ccf81 (#1121,
# RDKB-64295 "Match MLO Assoc addresses", merged 2026-06-01) added a
# Broadcom-specific block in source/apps/levl/wifi_levl.c that
# references VENDOR_MLO_OUI_TYPE -- a macro defined nowhere upstream.
# Without this hotfix, ccsp-one-wifi do_compile fails under
# -DCONFIG_IEEE80211BE with "'VENDOR_MLO_OUI_TYPE' undeclared". The
# patch defines the macro as a sentinel (0xFF) inside #ifndef so it
# disappears the moment upstream ships the canonical definition.
# DROP this entry once upstream OneWifi defines the macro.
SRC_URI += " \
    file://upstream-hotfix-math-utils-libwebconfig-guard.patch \
    "

# CORE-1087: Ship Plume onewifi_pre_start variants that copy the
# EasyMesh DM JSON schema (Data_Elements_JSON_Schema_v3.0.json and
# related config) into /nvram before OneWifi/EasyMesh come up.
# Without this, /nvram is empty on first boot and Data Elements never
# register on RBus. do_install:append below picks the ctrl or ext
# variant per DISTRO_FEATURES.
#
# Only the variant matching the current DISTRO_FEATURES is added to
# SRC_URI (mirroring the upstream ccsp-one-wifi.bbappend pattern), so
# do_unpack copies exactly one onewifi_pre_*.sh into ${WORKDIR}. This
# matters because the shared cortexa53 WORKDIR is also consumed by the
# vendor meta-rdk-mtk-bpir4 bbappend, whose do_install:append globs
# ${WORKDIR}/onewifi_pre_*.sh -- if more than one variant is present
# 'install' treats the destination as a directory and do_install fails.
SRC_URI += "${@bb.utils.contains('DISTRO_FEATURES', 'EasyMesh', bb.utils.contains('DISTRO_FEATURES', 'em_extender', ' file://onewifi_pre_start_em_ext.sh', ' file://onewifi_pre_start_em_ctrl.sh', d), '', d)}"

EXTRA_OECONF:append = " PLATFORM_BANANAPI=true "

do_compile:prepend() {
    touch ${S}/scripts/mesh_aclmac.sh
    touch ${S}/scripts/mesh_setip.sh
    touch ${S}/scripts/meshapcfg.sh
    touch ${S}/scripts/handle_mesh
    touch ${S}/scripts/mesh_status.sh
}

# ---------------------------------------------------------------------
# Distro-feature wiring (preserved from the previous bbappend)
# ---------------------------------------------------------------------
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'EasyMesh', ' -DEASY_MESH_NODE ', '', d)}"
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'em_extender', bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', ' -DUWM_EXT_WPS_SUPPORT ', '', d), '', d)}"
# UWM_CTRL_WPS_SUPPORT is the controller (gateway) side of EasyMesh WPS
# onboarding: never defined on em_extender builds.
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'em_extender', '', bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', ' -DUWM_CTRL_WPS_SUPPORT ', '', d), d)}"

do_install:append() {
    install -m 777 ${WORKDIR}/${@bb.utils.contains('DISTRO_FEATURES', 'EasyMesh', bb.utils.contains('DISTRO_FEATURES', 'em_extender', 'onewifi_pre_start_em_ext.sh', 'onewifi_pre_start_em_ctrl.sh', d), 'onewifi_pre_start.sh', d)} ${D}/usr/ccsp/wifi/onewifi_pre_start.sh
}

