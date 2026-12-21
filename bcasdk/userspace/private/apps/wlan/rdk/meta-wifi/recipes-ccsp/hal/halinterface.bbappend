require ccsp_common_util.inc
FILESEXTRAPATHS_prepend := "${THISDIR}/${PN}:"

python() {
    import re

    rdk_branch = d.getVar('CMF_GIT_BRANCH') or ""
    rel_year = brcm_rdk_release_year(d)
    rel_q = brcm_rdk_release_quarter(d)

    if rdk_branch == 'rdk-next' or re.match(r'.*2024q2.*', rdk_branch): 
        d.appendVar('SRC_URI',' file://brcm-add-encr_aes_gcmp256-rdk_next.patch')
    elif rel_year < 2024:
        d.appendVar('SRC_URI',' file://brcm-add-encr_aes_gcmp256.patch')

    if rel_year == 2024:
        d.appendVar('SRC_URI',' file://0002-add-a-few-country-code.patch')

    if rel_year < 2025 or ( rel_year == 2025 and rel_q <= 1):
        d.appendVar('SRC_URI',' file://0001-support-sae-ext.patch')
    else:
        if rel_year == 2025 and rel_q == 2:
            d.appendVar('SRC_URI',' file://0001-support-sae-ext-2025b2.patch')
        else:
            d.appendVar('DEPENDS', ' rdk-wifi-halif')

    has_onewifi = bb.utils.contains('DISTRO_FEATURES', 'OneWifi', True, False, d)
    if (rel_year < 2025 or ( rel_year == 2025 and rel_q <= 2)) and has_onewifi:
        d.appendVar('SRC_URI',' file://0011-halinterface-add-sig-dbm-support-mgmt-frame.patch')
}


do_pre_patch() {
	# convert dos to unix format
	if [ -f ${S}/wifi_hal_generic.h ]; then
		sed -i 's/\r//' ${S}/wifi_hal_generic.h
	fi
	if [ -f ${S}/wifi_hal_ap.h ]; then
		sed -i 's/\r//' ${S}/wifi_hal_ap.h
	fi
}

addtask pre_patch before do_patch after do_unpack
