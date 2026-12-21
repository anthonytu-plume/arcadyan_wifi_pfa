require ccsp_common_brcm.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/webui:"

EXTRA_OECONF += "PHP_RPATH=no"

SRC_URI:append = " \
    ${CMF_GIT_ROOT}/rdkb/devices/raspberrypi/sysint;protocol=${CMF_GIT_PROTOCOL};branch=${CMF_GIT_BRANCH};destsuffix=sysint/devicerpi;name=rdkbsysintrpi \
"
SRCREV_rdkbsysintrpi = "${AUTOREV}"

SRC_URI:append = " \
	 file://CcspWebUI.sh \
	 file://CcspWebUI.service \
"

inherit systemd

do_install:append () {
    install -d ${D}${sysconfdir}
    install -d ${D}${base_libdir}/rdk/
    install -d ${D}${systemd_unitdir}/system/
    #Install jst files specific for xb6
    install -m 755 ${S}/../xb6/jst/*.jst ${D}/usr/www2
    install -m 755 ${S}/../xb6/jst/actionHandler/*.jst ${D}/usr/www2/actionHandler

    install -m 755 ${WORKDIR}/CcspWebUI.sh ${D}${base_libdir}/rdk/
    install -m 644 ${WORKDIR}/CcspWebUI.service ${D}${systemd_unitdir}/system/

    sed -i '/Security.X_COMCAST-COM_KeyPassphrase/a \
        \t\t\tsetStr("Device.DeviceInfo.X_RDKCENTRAL-COM_ConfigureWiFi", "false", true);' ${D}/usr/www2/actionHandler/ajaxSet_wireless_network_configuration_redirection.jst
    sed -i "s/\$clients_RSSI\[strtoupper(\$Host\[\$i\.toString\(\)\]\['PhysAddress'\])\]/\$Host\[\$i\.toString\(\)\]\['X_CISCO_COM_RSSI'\]/g" ${D}/usr/www2/connected_devices_computers.jst
    sed -i "s/\$wnStatus= (\$wan_enable==\"true\" \&\& \$wan_status==\"Down\") ? \"true\" : \"false\";/\$wnStatus= (\$wan_enable==\"true\" \&\& \$wan_status==\"Up\") ? \"true\" : \"false\";/g" ${D}/usr/www2/wan_network.jst
    sed -i "s/if((!strcmp(\$url, \$Wan_IPv4) || ((inet_pton(\$url)!=\"\") || (inet_pton(\$Wan_IPv6!==\"\"))) \&\&(inet_pton(\$url) == inet_pton(\$Wan_IPv6)))){/if((!strcmp(\$url, \$Wan_IPv4) || ((inet_pton(\$url)!=\"\") \&\& (inet_pton(\$Wan_IPv6!==\"\"))) \&\&(inet_pton(\$url) == inet_pton(\$Wan_IPv6)))){/g" ${D}/usr/www2/index.jst
    sed -i "s/\$Wan_IPv4 = getStr(\"Device.X_CISCO_COM_CableModem.IPAddress\");/\$Wan_IPv4 = getStr(\"Device.DeviceInfo.X_COMCAST-COM_CM_IP\");/g" ${D}/usr/www2/index.jst
    sed -i "s/\$Wan_IPv4 = getStr(\"Device.X_CISCO_COM_CableModem.IPAddress\");/\$Wan_IPv4 = getStr(\"Device.DeviceInfo.X_COMCAST-COM_CM_IP\");/g" ${D}/usr/www2/captiveportal.jst
    sed -i "s/if((!strcmp(\$url, \$Wan_IPv4) || ((inet_pton(\$url)!=\"\") || (inet_pton(\$Wan_IPv6!==\"\"))) \&\&(inet_pton(\$url) == inet_pton(\$Wan_IPv6)))){/if((!strcmp(\$url, \$Wan_IPv4) || ((inet_pton(\$url)!=\"\") \&\& (inet_pton(\$Wan_IPv6!==\"\"))) \&\&(inet_pton(\$url) == inet_pton(\$Wan_IPv6)))){/g" ${D}/usr/www2/captiveportal.jst
    sed -i "s/\/usr\/www/\/usr\/www2/g" ${D}${systemd_unitdir}/system/CcspWebUI.service

    #Check erouter0's existence on Broadcom platform
    sed -e '/erouter0:$HTTP_PORT/ s/^#*/if \[ -d "\/sys\/class\/net\/erouter0" \] \nthen\n/' -i ${D}${sysconfdir}/webgui.sh
    sed -e '/erouter0:$HTTP_PORT/ a else\n    echo "erouter0 is not up yet"\nfi' -i ${D}${sysconfdir}/webgui.sh
    sed -i "s/if \[ \"x\$BOX_TYPE\" != \"xrpi\" \]/if \[ \"x\$BOX_TYPE\" != \"xrpi\" \] \&\& \[ \"x\$BOX_TYPE\" != x\"BRCM\" \]/g" ${D}${sysconfdir}/webgui.sh
    sed -e '/server.pem/ s/^#*/echo "Removed server.pem references for Broadcom"\n#/' -i ${D}${sysconfdir}/webgui.sh
    sed -e '/echo "Lighttpd process was already running"/d' -i ${D}${base_libdir}/rdk/CcspWebUI.sh

    sed -i 's|\$out = exec("ifconfig lan0");|\$out = exec("ifconfig brlan0");\nif (!\$out) \$out = exec("ifconfig lan0");|' ${D}/usr/www2/local_ip_configuration.jst
    sed -i 's|\$idArr = explode(",", getInstanceIds(\$fistDSif+"IPv6Address."));|\$idArr = (!\empty(\$fistDSif)) ? explode(",", getInstanceIds(\$fistDSif+"IPv6Address.")) : [];|' ${D}/usr/www2/local_ip_configuration.jst
    # Guard $local_ipv6_arr: when no fe80:: address exists, $tmp1[0] is undefined,
    # explode(':', undefined) returns undefined, and $local_ipv6_arr[0] throws TypeError -> HTTP 500.
    sed -i 's|\$local_ipv6 = \$tmp1\[0\];|\$local_ipv6 = \$tmp1[0] \|\| "";|' ${D}/usr/www2/local_ip_configuration.jst
    sed -i "s|\\\$local_ipv6_arr = explode(':', \\\$local_ipv6);|\$local_ipv6_arr = \$local_ipv6 ? explode(':', \$local_ipv6) : [];|" ${D}/usr/www2/local_ip_configuration.jst
    # Guard $ipv6_prefix_arr: IPv6Prefix.1.Prefix may be empty -> $prefix_arr[0] = undefined
    # -> explode(':', undefined) = undefined -> count(undefined) throws TypeError -> HTTP 500.
    sed -i "s|\\\$ipv6_prefix_arr = explode(':', \\\$prefix_arr\[0\]);|\$ipv6_prefix_arr = \$prefix_arr[0] ? explode(':', \$prefix_arr[0]) : [];|" ${D}/usr/www2/local_ip_configuration.jst
    # Guard $v6_beg_add_arr and $v6_end_add_arr: DHCPv6 pool addresses may be empty/undefined.
    sed -i "s|\\\$v6_beg_add_arr = explode(':', \\\$v6_begin_addr);|\$v6_beg_add_arr = \$v6_begin_addr ? explode(':', \$v6_begin_addr) : [];|" ${D}/usr/www2/local_ip_configuration.jst
    sed -i "s|\\\$v6_end_add_arr = explode(':', \\\$v6_end_addr);|\$v6_end_add_arr = \$v6_end_addr ? explode(':', \$v6_end_addr) : [];|" ${D}/usr/www2/local_ip_configuration.jst
}

do_install:append:aarch64 () {
     sed -i "s/count(\$IDs)-1/count(\$IDs)-2/g"  ${D}/usr/www2/actionHandler/ajax_managed_devices.jst
     sed -i "s/count(\$IDs)-1/count(\$IDs)-2/g"  ${D}/usr/www2/actionHandler/ajax_managed_services.jst
     sed -i "s/count(\$IDs)-1/count(\$IDs)-2/g"  ${D}/usr/www2/actionHandler/ajax_port_forwarding.jst
     sed -i "/getInstanceIDs(\"Device.Hosts.Host.\")/a \$hostIDs=\$hostIDs[count(\$hostIDs)-2];" ${D}/usr/www2/managed_devices_add_computer_allowed.jst
     sed -i "/getInstanceIDs(\"Device.Hosts.Host.\")/a \$hostIDs=\$hostIDs[count(\$hostIDs)-2];" ${D}/usr/www2/managed_devices_add_computer_blocked.jst
     sed -i "s/\$clients_RSSI\[strtoupper(\$Host\[\$i.toString()\]\['PhysAddress'\])\]/\$Host\[\$i\]\['X_CISCO_COM_RSSI'\]/g" ${D}/usr/www2/connected_devices_computers.jst
}

SYSTEMD_SERVICE:${PN} += "CcspWebUI.service"
FILES:${PN} += "${systemd_unitdir}/system/CcspWebUI.service ${base_libdir}/rdk/*"

