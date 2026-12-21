require ccsp_common_brcm.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://0001-wifi-oem-default-not-supported.patch \
    file://bbhm_def_cfg_brcm.xml \
"


do_install:append() {
    # Config files and scripts
    install -d ${D}/usr/ccsp/config
    install -m 755 ${S}/scripts/bbhm_patch.sh ${D}/usr/ccsp/psm/bbhm_patch.sh
    install -m 644 ${S}/../bbhm_def_cfg_brcm.xml ${D}/usr/ccsp/config/bbhm_def_cfg.xml
}

