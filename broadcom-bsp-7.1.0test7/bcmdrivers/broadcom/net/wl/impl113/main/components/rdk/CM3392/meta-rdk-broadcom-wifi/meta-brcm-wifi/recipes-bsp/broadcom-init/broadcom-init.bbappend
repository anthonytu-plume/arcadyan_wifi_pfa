do_configure:append() {
    sed -i '/FORCE_OVS_ACTIVATIVATION/d' ${WORKDIR}/brcmstb.conf
}
