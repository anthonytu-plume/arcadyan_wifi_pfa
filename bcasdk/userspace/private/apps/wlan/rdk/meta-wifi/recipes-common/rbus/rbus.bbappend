require ccsp_common_util.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

python() {
    rel_year = brcm_rdk_release_year(d)
    rel_q = brcm_rdk_release_quarter(d)

    if rel_year < 2025 or ( rel_year == 2025 and rel_q <= 2):
        d.appendVar('SRC_URI',' file://0001-fix-wifi-apply-timeout.patch')
    else:
        d.appendVar('SRC_URI',' file://0001-fix-wifi-apply-timeout-after2025q4.patch')
}
