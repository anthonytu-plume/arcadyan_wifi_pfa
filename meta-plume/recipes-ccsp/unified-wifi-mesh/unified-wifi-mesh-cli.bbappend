# meta-plume override for the upstream unified-wifi-mesh-cli recipe.
#
# Source policy: same as unified-wifi-mesh.bbappend -- pull directly
# from rdkcentral/unified-wifi-mesh (no plume-design fork) and apply
# the same Plume CORE patches under files/unified-wifi-mesh/ so all
# three unified-wifi-mesh-* recipes see an identical source tree.
#
# This recipe does NOT fetch OneWifi as a sub-source (only the main
# unified-wifi-mesh.bb does); OneWifi headers/libraries are picked up
# from the sysroot at build time via DEPENDS = "ccsp-one-wifi ...".

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:remove = "git://github.com/rdkcentral/unified-wifi-mesh.git;nobranch=1;protocol=https;name=Unified-wifi-mesh-cli"
SRC_URI       += "git://github.com/rdkcentral/unified-wifi-mesh.git;protocol=https;branch=develop;name=Unified-wifi-mesh-cli"
SRCREV_Unified-wifi-mesh-cli = "a3f96c2d7a1983385aee8372f6fe7bd33d0faf7d"

SRC_URI += " \
    file://CORE-1649-sync-multi-instance-tr181-data-elements-for-em.patch;patchdir=src/import \
    file://CORE-1788-sync-code-for-sta-table.patch;patchdir=src/import \
    file://CORE-1379-sync-code-for-device-table.patch;patchdir=src/import \
    file://CORE-2365-easymesh-connection-instability-fixes.patch;patchdir=src/import \
    file://CORE-1648-controller-initiated-steering-using-rbus.patch;patchdir=src/import \
    file://CORE-1183-implement-meshgaps-ap-sta-metrics.patch;patchdir=src/import \
    file://CORE-2027-refresh-ap-metrics-method-support.patch;patchdir=src/import \
    file://CORE-2277-fix-usp-dataelements-network-get-errors.patch;patchdir=src/import \
    file://CORE-2408-CurrentOperatingClassProfile-is-not-populated.patch;patchdir=src/import \
    file://CORE-732-uwm-backhaul-optimisation.patch;patchdir=src/import \
    file://CORE-2224-Agent-info-not-updated-in-Controller.patch;patchdir=src/import \
    file://CORE-1430-Implement-Steering-Policy-for-Local-and-BT.patch;patchdir=src/import \
    file://CORE-2462-Ext-Agent-not-re-onboarding-if-GW-reboots.patch;patchdir=src/import \
    file://CORE-2241-uwm-em-agent-memory-and-logging.patch;patchdir=src/import \
    file://CORE-2489-uwm-bsta-disallow-policy.patch;patchdir=src/import \
    file://CORE-2546-report-signalstrength-as-rcpi.patch;patchdir=src/import \
    file://CORE-2490-uwm-hitless.patch;patchdir=src/import \
    file://CORE-2355-uwm-policy-candidate-race.patch;patchdir=src/import \
    file://CORE-2689-capable-operating-class-profile.patch;patchdir=src/import \
    file://CORE-2504-SetSSID-Operate-command-2.4G-passphrase-no.patch;patchdir=src/import \
    file://CORE-2758-RDKB-Extender-left-in-broken-state-after.patch;patchdir=src/import \
    file://CORE-2942-Remove-Autoconfig-Renew-stored-controller-AL-MAC-check.patch;patchdir=src/import \
    file://CORE-3081-de-sta-topology-orch-fixes.patch;patchdir=src/import \
    file://CORE-3171-uwm-ap-mld-tlv-spec-parse-ssid.patch;patchdir=src/import \
    file://CORE-3027-RDKBWIFI-612-publish-disassociation-event.patch;patchdir=src/import \
    file://CORE-3027-uwm-de-collectioninterval-mapcap-steeringstats-associationevent.patch;patchdir=src/import \
"

