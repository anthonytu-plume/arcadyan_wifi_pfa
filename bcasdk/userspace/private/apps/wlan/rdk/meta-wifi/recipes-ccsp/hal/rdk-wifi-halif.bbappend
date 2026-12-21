FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

require ccsp_common_util.inc

SRC_URI:append = " file://0001-support-sae-ext.patch"

python() {
    rel_year = brcm_rdk_release_year(d)
    rel_q = brcm_rdk_release_quarter(d)

    if (rel_year == 2025 and rel_q == 4):
        d.appendVar('SRC_URI',' file://0002-add-sig-dmb-support-mgmt-frame.patch')
    elif (rel_year == 2026 and rel_q == 2):
        d.appendVar('SRC_URI',' file://0002-2026q2-add-sig-dbm-support-mgmt-frame.patch')
}
