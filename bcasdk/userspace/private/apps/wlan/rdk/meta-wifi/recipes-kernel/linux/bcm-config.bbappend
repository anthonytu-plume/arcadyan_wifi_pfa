WLIMPL_DIR := "bcmdrivers/broadcom/net/wl/${@os.path.basename(d.getVar('WLIMPL_PATH'))}"

SRC_URI += "\
        file://bcmdrivers/broadcom/net/wl/cperouter_init_config.pl;subdir=source \
        file://bcmdrivers/broadcom/net/wl/wlconf_adjust.pl;subdir=source \
        file://patches/utility.sh;subdir=source \
        file://${WLIMPL_DIR}/main/components/router/config/;subdir=source \
"

do_install_append() {
    mkdir -p ${D}/bcm-config/${WLIMPL_DIR}/main/components/router/config
    cp ${B}/${WLIMPL_DIR}/main/components/router/config/defconfig-4.1-vista-dhdap-bca-cperouter \
       ${D}/bcm-config/${WLIMPL_DIR}/main/components/router/config
}

#bcm-config is the first recipe to run, but it will run do_pre_fetch to patch the bcasdk first
do_fetch[depends] += "hal-wifi-broadcom:do_pre_fetch"
