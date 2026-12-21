NGBCA_EXTRA_TARGETS += " hnd_dongle "

WIFI_SRC_DIR :="bcmdrivers/broadcom/net/wl"

SRC_URI += "\
        file://${WIFI_SRC_DIR}/shared/;subdir=source \
        file://${WIFI_SRC_DIR}/Makefile;subdir=source \
"
#SRC_URI:append = " ${EXTRA_SRC_URI}"

python () {
    wifi_src_dir = "/bcmdrivers/broadcom/net/wl/"
    wlimpl_dir = wifi_src_dir + os.path.basename(d.getVar('WLIMPL_PATH')) + "/"
    brcm_utilities.append_SRC_URI(d, wlimpl_dir, [])
}

do_compile[network] = "1"

do_install_append() {
    #install dongle firmwares etc.
    brcm_install ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/etc/wlan  ${D}/etc/wlan
    #do not need to install antgdata as it will be installed in  bcm-userspace
    rm -rf ${D}/etc/wlan/antgdata
}
