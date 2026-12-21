SYSTEMD_SERVICE:${PN} = ""

FILES:${PN}:append = " /lib/systemd/system/dnsmasq.service"

SYSTEMD_SERVICE:${PN} = "dnsmasq.service"

do_install:append:broadband(){
        sed -i '/Restart=always/s/^/#/' ${D}${systemd_unitdir}/system/dnsmasq.service
        sed -i '/#Restart=always/a RemainAfterExit=yes' ${D}${systemd_unitdir}/system/dnsmasq.service

        sed -i 's/\"XB3\" ]/& || [ \"$BOX_TYPE\" = \"rpi\" ]/' ${D}${base_libdir}/rdk/dnsmasqLauncher.sh
}
