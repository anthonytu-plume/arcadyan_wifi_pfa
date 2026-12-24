FILESEXTRAPATHS:prepend := "${THISDIR}/files/rdk-wifi-hal:${THISDIR}/files:"

SRC_URI:remove = "git://github.com/rdkcentral/rdk-wifi-hal.git;protocol=https;branch=main;name=rdk-wifi-hal"
SRC_URI       += "git://github.com/rdkcentral/rdk-wifi-hal.git;protocol=https;branch=develop;name=rdk-wifi-hal"

SRCREV_rdk-wifi-hal = "f7745595da356c763cc33b5cddbefba9a3732683"

SRC_URI += " \
    file://CORE-1194-easymesh-onboarding-using-wps-pbc.patch;patchdir=.. \
    file://CORE-1648-controller-initiated-steering-using-rbus.patch;patchdir=.. \
    file://CORE-1183-banana-pi-impl-get-radio-channel-stats.patch;patchdir=.. \
    file://CORE-1183-banana-pi-impl-get-ssid-traffic-stats.patch;patchdir=.. \
    file://CORE-1183-banana-pi-improve-sta-stats-handler.patch;patchdir=.. \
    file://CORE-2241-reduce-idle-nl80211-cpu.patch;patchdir=.. \
    file://CORE-2489-hal-bsta-disallow-policy.patch;patchdir=.. \
    file://CORE-2520-banana-pi-populate-signal-strength.patch;patchdir=.. \
    file://CORE-2519-Client-kick-only-removes-sta-entry-client.patch;patchdir=.. \
    file://CORE-2519-Client-disconnected-but-entry-is-not-remove.patch;patchdir=.. \
    file://CORE-2490-hal-hitless.patch;patchdir=.. \
    file://CORE-2355-repeat-extender-wps-onboarding.patch;patchdir=.. \
    file://CORE-2850-hal-wps-onboarding.patch;patchdir=.. \
    file://CORE-2942-hal-include-wds-sta-in-ap-sta-list.patch;patchdir=.. \
    file://CORE-3081-hal-follow-bsta-channel-and-guard-set-ap.patch;patchdir=.. \
    file://CORE-2939-hal-report-global-op-class.patch;patchdir=.. \
    file://CORE-2892-Skip-scan-start-notify-when-backhaul-crede.patch;patchdir=.. \
"


CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'EasyMesh', ' -DEASY_MESH_NODE  ', '', d)}"
CFLAGS:append = "${@bb.utils.contains('DISTRO_FEATURES', 'em_extender', bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', ' -DUWM_EXT_WPS_SUPPORT', '', d), '', d)}"

# InterfaceMap variants (extender / EasyMesh only):
#   - InterfaceMap_em.json     : extender map; MldName=mld0 only on private_ssid_5g
#                                (2.4/6G private are standalone — match GW runtime)
#   - InterfaceMap_em_wps.json     : controller WPS map with wifi0.4/wifi1.4 onboarding APs
#   - InterfaceMap_em_wps_ext.json : extender WPS map (mesh STA onboarding only)
# InterfaceMap selection:
#   - EasyMesh + em_wps_support + em_extender -> InterfaceMap_em_wps_ext.json
#   - EasyMesh + em_wps_support                -> InterfaceMap_em_wps.json
#   - EasyMesh (no em_wps_support) -> InterfaceMap_em.json
#   - No EasyMesh                -> InterfaceMap.json (gateway map; no WPS variant needed)
#
# EasymeshCfg variants:
#   - EasymeshCfg.json         : EasyMesh controller (gw)
#   - EasymeshCfg_ext.json     : EasyMesh extender
#   - EasymeshCfg_ext_wps.json : EasyMesh extender, WPS variant
# EasymeshCfg selection:
#   - EasyMesh + em_extender + em_wps_support  -> EasymeshCfg_ext_wps.json
#   - EasyMesh + em_extender (no em_wps_support) -> EasymeshCfg_ext.json
#   - EasyMesh (no em_extender)                -> EasymeshCfg.json
#   - No EasyMesh                              -> (none)
SRC_URI += " \
  ${@bb.utils.contains('DISTRO_FEATURES', 'EasyMesh', \
        bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', \
              bb.utils.contains('DISTRO_FEATURES', 'em_extender', 'file://InterfaceMap_em_wps_ext.json ', 'file://InterfaceMap_em_wps.json ', d), \
              'file://InterfaceMap_em.json ', d), \
        'file://InterfaceMap.json ', d)} \
  ${@bb.utils.contains('DISTRO_FEATURES', 'EasyMesh', \
        bb.utils.contains('DISTRO_FEATURES', 'em_extender', \
              bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', 'file://EasymeshCfg_ext_wps.json ', 'file://EasymeshCfg_ext.json ', d), \
              'file://EasymeshCfg.json ', d), \
        ' ', d)} \
"
# If another layer's do_install globs InterfaceMa*.json / Easymesh*.json, two unpacked JSONs break
# GNU install. Drop the non-WPS copy from WORKDIR when the WPS variant is present (belt-and-suspenders
# if SRC_URI:remove did not strip the other layer's file:// entry).
do_install:prepend() {
	if [ -f ${WORKDIR}/InterfaceMap_em_wps.json ] && [ -f ${WORKDIR}/InterfaceMap_em.json ]; then
		rm -f ${WORKDIR}/InterfaceMap_em.json
	fi
	if [ -f ${WORKDIR}/InterfaceMap_em_wps_ext.json ]; then
		rm -f ${WORKDIR}/InterfaceMap_em_wps.json ${WORKDIR}/InterfaceMap_em.json
	fi
	if [ -f ${WORKDIR}/EasymeshCfg_ext_wps.json ] && [ -f ${WORKDIR}/EasymeshCfg_ext.json ]; then
		rm -f ${WORKDIR}/EasymeshCfg_ext.json
	fi
}

do_install:append() {
  install -d ${D}/usr/ccsp/wifi
  DISTRO_EM_ENABLED="${@bb.utils.contains('DISTRO_FEATURES','EasyMesh','true','false',d)}"
  DISTRO_EM_EXTENDER_ENABLED="${@bb.utils.contains('DISTRO_FEATURES','em_extender','true','false',d)}"
  DISTRO_EM_WPS_ENABLED="${@bb.utils.contains('DISTRO_FEATURES','em_wps_support','true','false',d)}"
  if [ $DISTRO_EM_ENABLED = 'true' ]; then
     if [ $DISTRO_EM_WPS_ENABLED = 'true' ]; then
        if [ $DISTRO_EM_EXTENDER_ENABLED = 'true' ]; then
           install -m 0644 ${WORKDIR}/InterfaceMap_em_wps_ext.json ${D}/usr/ccsp/wifi/InterfaceMap.json
        else
           install -m 0644 ${WORKDIR}/InterfaceMap_em_wps.json ${D}/usr/ccsp/wifi/InterfaceMap.json
        fi
     else
        install -m 0644 ${WORKDIR}/InterfaceMap_em.json ${D}/usr/ccsp/wifi/InterfaceMap.json
     fi
     install -d ${D}/usr/ccsp/EasyMesh
     if [ $DISTRO_EM_EXTENDER_ENABLED = 'true' ]; then
        if [ $DISTRO_EM_WPS_ENABLED = 'true' ]; then
           install -m 0644 ${WORKDIR}/EasymeshCfg_ext_wps.json ${D}/usr/ccsp/EasyMesh/EasymeshCfg.json
        else
           install -m 0644 ${WORKDIR}/EasymeshCfg_ext.json ${D}/usr/ccsp/EasyMesh/EasymeshCfg.json
        fi
     else
        install -m 0644 ${WORKDIR}/EasymeshCfg.json ${D}/usr/ccsp/EasyMesh/EasymeshCfg.json
     fi
  else
     install -m 0644 ${WORKDIR}/InterfaceMap.json ${D}/usr/ccsp/wifi/InterfaceMap.json
  fi
}
