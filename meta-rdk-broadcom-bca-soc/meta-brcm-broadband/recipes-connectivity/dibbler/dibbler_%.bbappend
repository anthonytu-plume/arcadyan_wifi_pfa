FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://broadcom-client-notify.sh \
"

do_install:append() {
    install -m 755 ${WORKDIR}/broadcom-client-notify.sh ${D}${base_libdir}/rdk/broadcom-client-notify.sh

    sed -i '/duid-type duid-ll/a\inactive-mode' ${D}/etc/dibbler/client_back.conf
    sed -i '/sysevent set wan_service-status started/d' ${D}/lib/rdk/client-notify.sh
    sed -i '/syscfg get IPv6subPrefix/,+8d' ${D}/lib/rdk/prepare_dhcpv6_config.sh

    # Add special Broadcom script to save the DHCPv6 options for PacketCable voice 
    #  This will insert the 'source' command below before the 'sample return code', which occurs only once
    #  in client-notify.sh. This guarantees only one insertion (and only one run) of broadcom-client-notify.sh
    sed -i "/sample return code/i source /lib/rdk/broadcom-client-notify.sh" ${D}${base_libdir}/rdk/client-notify.sh
}
