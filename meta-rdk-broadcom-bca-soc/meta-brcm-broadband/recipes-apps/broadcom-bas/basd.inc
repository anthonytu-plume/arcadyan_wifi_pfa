SUMMARY = "Broadcom BAS Daemon"
SECTION = "apps"
LICENSE = "CLOSED"

inherit systemd
inherit cmake

# Additional dependency configuration
DEPENDS +=  "bcm-userspace unzip-native openssl dtc sqlite3 nanomsg cjson libuv paho-mqtt-c uriparser elfutils json-c"
RDEPENDS:${PN} += " bash openssl dtc sqlite3 nanomsg cjson libuv paho-mqtt-c uriparser json-c"

# Package configuration
FILES:${PN} = " \
    /lib/librdd-client.so \
    /lib/libsentinel.so \
    /bin/rdd \
    /bin/rgclient \
    /etc \
    /lib/systemd/system \
"

FILES:${PN} += "${@bb.utils.contains('BRCM_WIFI_SUPPORT', 'y', '/bin/rdd_wifi /bin/wifi_hal_test', '', d)}"

FILES:${PN}-dev = " \
    /usr/include/bas.h         \
    /usr/include/bas_client.h  \
    /usr/include/bas_debug_log.h \
    /usr/include/bas_defines.h \
    /usr/include/bmon_uri.h    \
    /usr/include/bas_priv.h    \
    /usr/include/bas_json.h    \
    /usr/include/blst_slist.h  \
    /usr/include/bmon_plugin.h \
    /usr/include/bas_base64.h  \
"

# Systemd service configuration
SYSTEMD_SERVICE:${PN} = "           \
    broadcom-basrdd.service      \
"
SYSTEMD_AUTO_ENABLE:${PN} = "disable"

