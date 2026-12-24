# meta-plume override for the upstream unified-wifi-mesh recipe.
#
# Source policy: build directly off rdkcentral/unified-wifi-mesh (no
# plume-design fork). Every Plume change is carried as a quilt patch
# under files/, named CORE-<id>-<slug>.patch so each patch is uniquely
# tied to a single tracked feature/bug.
#
# Upstream also fetches OneWifi as destsuffix=git/OneWifi. UWM compiles
# against ccsp-one-wifi sysroot headers/libs (DEPENDS), not that tree, so
# we drop the OneWifi sub-fetch and do not apply OneWifi patches here.
# OneWifi Plume patches live only in ccsp-one-wifi[-libwebconfig].bbappend.
#
# To refresh the unified-wifi-mesh patch set after rebasing onto a
# newer upstream develop tip, regenerate each patch from its source
# commit with:
#
#     git format-patch -1 --no-signature --no-stat --keep-subject \
#         <sha> -o meta-plume/recipes-ccsp/unified-wifi-mesh/files/
#
# and rename the emitted file to CORE-<id>-<slug>.patch.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Switch unified-wifi-mesh from upstream's nobranch=1 SRCREV to the
# develop branch where the Plume patches under files/ were authored.
# The URL stays on rdkcentral -- we never point at any internal mirror.
SRC_URI:remove = "git://github.com/rdkcentral/unified-wifi-mesh.git;nobranch=1;protocol=https;name=Unified-wifi-mesh"
SRC_URI       += "git://github.com/rdkcentral/unified-wifi-mesh.git;protocol=https;branch=develop;name=Unified-wifi-mesh"

# Pin the unified-wifi-mesh source to a specific develop-branch SHA.
# Bump this only when intentionally moving the baseline; verify each
# patch under files/ still applies (do_patch / quilt) before merging.
SRCREV_Unified-wifi-mesh = "a3f96c2d7a1983385aee8372f6fe7bd33d0faf7d"
SRCREV_FORMAT = "Unified-wifi-mesh"

# Drop unused OneWifi sub-source (headers/libs come from ccsp-one-wifi).
SRC_URI:remove += "git://github.com/rdkcentral/OneWifi.git;branch=develop;protocol=https;name=OneWifi;destsuffix=git/OneWifi"

# Plume patches on unified-wifi-mesh (applied to ${S} = ${WORKDIR}/git).
# Order matters: each patch builds on the previous tree state.
SRC_URI += " \
    file://CORE-1649-sync-multi-instance-tr181-data-elements-for-em.patch \
    file://CORE-1788-sync-code-for-sta-table.patch \
    file://CORE-1379-sync-code-for-device-table.patch \
    file://CORE-2365-easymesh-connection-instability-fixes.patch \
    file://CORE-1648-controller-initiated-steering-using-rbus.patch \
    file://CORE-1183-implement-meshgaps-ap-sta-metrics.patch \
    file://CORE-2027-refresh-ap-metrics-method-support.patch \
    file://CORE-2277-fix-usp-dataelements-network-get-errors.patch \
    file://CORE-2408-CurrentOperatingClassProfile-is-not-populated.patch \
    file://CORE-539-add-tr181-de-channel-selection.patch \
    file://CORE-2062-fix-channel-selection-and-channel-scan.patch \
    file://CORE-732-uwm-backhaul-optimisation.patch \
    file://CORE-2224-Agent-info-not-updated-in-Controller.patch \
    file://CORE-1430-Implement-Steering-Policy-for-Local-and-BT.patch \
    file://CORE-2462-Ext-Agent-not-re-onboarding-if-GW-reboots.patch \
    file://CORE-2241-uwm-em-agent-memory-and-logging.patch \
    file://CORE-2489-uwm-bsta-disallow-policy.patch \
    file://CORE-2546-report-signalstrength-as-rcpi.patch \
    file://CORE-2490-uwm-hitless.patch \
    file://CORE-2355-uwm-policy-candidate-race.patch \
    file://CORE-2689-capable-operating-class-profile.patch \
    file://CORE-2504-SetSSID-Operate-command-2.4G-passphrase-no.patch \
    file://CORE-2758-RDKB-Extender-left-in-broken-state-after.patch \
    file://CORE-2942-Remove-Autoconfig-Renew-stored-controller-AL-MAC-check.patch \
    file://CORE-3081-de-sta-topology-orch-fixes.patch \
    file://CORE-3171-uwm-ap-mld-tlv-spec-parse-ssid.patch \
    file://CORE-3027-RDKBWIFI-612-publish-disassociation-event.patch \
    file://CORE-3027-uwm-de-collectioninterval-mapcap-steeringstats-associationevent.patch \
"
SRC_URI += " \
    file://setup_data_elements_pre.sh \
    file://partof_onewifi.conf \
"

CFLAGS:remove = " -D_PLATFORM_BANANAPI_R4_ "
CPPFLAGS:remove = " -D_PLATFORM_BANANAPI_R4_ "
CPPFLAGS:append = " -DRDKB_BUILD "
CFLAGS:remove += " -DRDKB_BUILD "

LDFLAGS:append = " \
    -lwifi_bus \
"

do_install:append() {
    install -d ${D}/usr/ccsp/EasyMesh
    install -m 755 ${WORKDIR}/git/src/ctrl/tr_181/wfa_data_model/Data_Elements_JSON_Schema_v3.0.json ${D}/usr/ccsp/EasyMesh

    if ${@bb.utils.contains('DISTRO_FEATURES','em_extender','true','false',d)}; then
        install -m 755 ${THISDIR}/files/setup_ext_pre.sh ${D}/usr/ccsp/EasyMesh/setup_ext_pre.sh
    fi

    install -d ${D}${systemd_unitdir}/system/em_agent.service.d
    install -d ${D}${systemd_unitdir}/system/ext_em_agent.service.d
    install -D -m 0644 ${WORKDIR}/partof_onewifi.conf ${D}${systemd_unitdir}/system/em_agent.service.d/
    install -D -m 0644 ${WORKDIR}/partof_onewifi.conf ${D}${systemd_unitdir}/system/ext_em_agent.service.d/
}

FILES:${PN} += " \
    /usr/ccsp/EasyMesh/Data_Elements_JSON_Schema_v3.0.json \
"
