require recipes-ccsp/ccsp/ccsp_common_brcm.inc

DEPENDS:append = " kernel-autoconf utopia-headers libsyswrapper"

LDFLAGS:append = " \
    -lsecure_wrapper \
"

# Consumer SDK: libhal_platform.so (installed from .shipped binary) has unresolved
# references to proprietary BCA libs (libcms_util.so, libdevctl.so, etc.) absent from
# the consumer sysroot.  WiFi CFLAGS (-D_ENABLE_BAND_STEERING_, etc.) enabled by the
# brcm968880GW machine cause utopia to directly call libhal_platform.so functions,
# making those transitive deps visible to the linker.  --allow-shlib-undefined tells the
# linker to accept unresolved symbols inside shared libraries; the BCA libs will be
# present at runtime on the target filesystem (installed by bcm-userspace).
LDFLAGS:append = " ${@'-Wl,--allow-shlib-undefined' if d.getVar('BCASDK_CONSUMER') else ''}"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://system_defaults \
    file://mcpd.conf \
    file://mcpd_bridge.conf \
    file://mcast_service.inc \
    file://mcast_service_ipv4.sh \
    file://mcast_service_ipv6.sh \
    file://0001-brcm-firewall.patch \
    file://0002-brcm-sshd.patch \
    file://0003-brcm-fix-trigger-coredump.patch \
    file://0004-brcm-igd.patch \
    file://0005-brcm-zebra-icmpv6-socket-stuck.patch \
    file://0006-brcm-utopia-init.patch \
    file://0006-service_udhcpc.c.patch \
    file://0007-brcm-brlan0-use-basemac.patch \
    file://0008-brcm-support-multilan-feature.patch \
    file://0009-brcm-erouter-mode-check-in-lan_handler.patch \
    file://0010-brcm-firewall-null-bus-handle.patch \
    file://0011-brcm-syscfg-backup-fsync.patch \
    file://02_bridge.patch \
    file://02_multinet.patch \
    file://10_firewall.patch \
    file://reconfigure_lan_queues.sh \
    file://service_bridge_brcm.sh \
    file://update_reset_reason.sh \
    "

CFLAGS:append = " -Wno-format-extra-args -Wno-error"

do_configure:prepend() {
    rm -f ${S}/source/include/autoconf.h
}

do_install:append() {

    # Don't install header files which are provided by utopia-headers
    rm -f ${D}${includedir}/utctx/autoconf.h
    rm -f ${D}${includedir}/utctx/utctx.h
    rm -f ${D}${includedir}/utctx/utctx_api.h
    rm -f ${D}${includedir}/utctx/utctx_rwlock.h

    # Config files and scripts
    install -d ${D}/rdklogs
    install -d ${D}/fss/gw/bin
    install -d ${D}/fss/gw/usr/bin
    install -d ${D}/fss/gw/usr/sbin
    install -d ${D}/fss/gw/etc/utopia/service.d
    install -d ${D}/var/spool/cron/crontabs

    install -d ${D}${sbindir}/
    install -d ${D}${sysconfdir}/utopia/service.d
    install -d ${D}${sysconfdir}/utopia/registration.d
    install -d ${D}${sysconfdir}/utopia/post.d
    install -d ${D}${sysconfdir}/IGD
    install -d ${D}${sysconfdir}/utopia/service.d/service_bridge
    install -d ${D}${sysconfdir}/utopia/service.d/service_ddns
    install -d ${D}${sysconfdir}/utopia/service.d/service_dhcp_server
    install -d ${D}${sysconfdir}/utopia/service.d/service_lan
    install -d ${D}${sysconfdir}/utopia/service.d/service_multinet
    install -d ${D}${sysconfdir}/utopia/service.d/service_syslog
    install -d ${D}${sysconfdir}/utopia/service.d/service_wan

    install -m 755 ${S}/source/scripts/init/system/utopia_init.sh ${D}${sysconfdir}/utopia/
    install -m 755 ${S}/source/scripts/init/service.d/*.sh ${D}${sysconfdir}/utopia/service.d/
    install -m 755 ${S}/source/scripts/init/service.d/service_bridge/*.sh ${D}${sysconfdir}/utopia/service.d/service_bridge
    install -m 755 ${S}/source/scripts/init/service.d/service_ddns/*.sh ${D}${sysconfdir}/utopia/service.d/service_ddns
    install -m 755 ${S}/source/scripts/init/service.d/service_dhcp_server/* ${D}${sysconfdir}/utopia/service.d/service_dhcp_server
    install -m 755 ${S}/source/scripts/init/service.d/service_lan/*.sh ${D}${sysconfdir}/utopia/service.d/service_lan
    install -m 755 ${S}/source/scripts/init/service.d/service_multinet/*.sh ${D}${sysconfdir}/utopia/service.d/service_multinet
    install -m 755 ${S}/source/scripts/init/service.d/service_syslog/*.sh ${D}${sysconfdir}/utopia/service.d/service_syslog
    install -m 755 ${S}/source/scripts/init/service.d/service_wan/*.sh ${D}${sysconfdir}/utopia/service.d/service_wan
    install -m 755 ${S}/source/scripts/init/service.d/service_firewall/firewall_log_handle.sh ${D}${sysconfdir}/utopia/service.d/
    install -m 644 ${S}/source/igd/src/inc/*.xml ${D}${sysconfdir}/IGD
    install -D -m 644 ${S}/source/scripts/init/syslog_conf/syslog.conf_default ${D}/fss/gw/${sysconfdir}/syslog.conf.${BPN}
    install -m 755 ${S}/source/scripts/init/syslog_conf/log_start.sh ${D}${sbindir}/
    install -m 755 ${S}/source/scripts/init/syslog_conf/log_handle.sh ${D}${sbindir}/
    install -m 755 ${S}/source/scripts/init/syslog_conf/syslog_conf_tool.sh ${D}${sbindir}/
    install -m 644 ${S}/source/scripts/init/service.d/event_flags ${D}${sysconfdir}/utopia/service.d/
    install -m 644 ${S}/source/scripts/init/service.d/rt_tables ${D}${sysconfdir}/utopia/service.d/rt_tables
    install -m 755 ${S}/source/scripts/init/service.d/service_cosa_arm.sh ${D}${sysconfdir}/utopia/service.d/service_cosa.sh
    install -m 755 ${S}/source/scripts/init/service.d/service_dhcpv6_client_arm.sh ${D}${sysconfdir}/utopia/service.d/service_dhcpv6_client.sh
    install -m 755 ${S}/source/scripts/init/system/need_wifi_default.sh ${D}${sysconfdir}/utopia/
    touch ${D}${sysconfdir}/dhcp_static_hosts

    # Platform-specific bridge handler
    rm -f ${D}${sysconfdir}/utopia/service.d/service_bridge_rpi.sh \
          ${D}${sysconfdir}/utopia/service.d/service_bridge_arm.sh \
          ${D}${sysconfdir}/utopia/service.d/service_bridge_puma7.sh
    install -m 755 ${WORKDIR}/service_bridge_brcm.sh ${D}${sysconfdir}/utopia/service.d/service_bridge.sh

    # Remove generic utopia multicast scripts if no_utopia_mcast is enabled
    if ${@bb.utils.contains('DISTRO_FEATURES', 'no_utopia_mcast', 'true', 'false', d)}; then
        rm -f ${D}${sysconfdir}/utopia/service.d/service_mcastproxy.sh \
              ${D}${sysconfdir}/utopia/service.d/service_mcastsnooper.sh \
              ${D}${sysconfdir}/utopia/service.d/service_mldproxy.sh
    fi

    # DHCPv6 client script cleanup based on dhcp_manager feature
    if ${@bb.utils.contains('DISTRO_FEATURES', 'dhcp_manager', 'true', 'false', d)}; then
        rm -f ${D}${sysconfdir}/utopia/service.d/service_dhcpv6_client*.sh
    else
        rm -f ${D}${sysconfdir}/utopia/service.d/service_dhcpv6_client_arm.sh \
              ${D}${sysconfdir}/utopia/service.d/service_dhcpv6_client_arm_bci.sh
    fi

    # Clean up other non-Broadcom and template scripts copied by *.sh wildcard
    rm -f ${D}${sysconfdir}/utopia/service.d/service_cosa_arm.sh \
          ${D}${sysconfdir}/utopia/service.d/vlan_util_xb6.sh \
          ${D}${sysconfdir}/utopia/service.d/rebooteMG.sh \
          ${D}${sysconfdir}/utopia/service.d/rebootiRouter.sh \
          ${D}${sysconfdir}/utopia/service.d/HANDLER_TEMPLATE*

    # Fix syntax error in service_misc.sh (-o inside [[ ... ]])
    if [ -f ${D}${sysconfdir}/utopia/service.d/service_misc.sh ]; then
        sed -i -e 's/\[\[ "\$RG_MD" = "1" -o "\$RG_MD" = "3" \]\]/[ "$RG_MD" = "1" -o "$RG_MD" = "3" ]/g' \
               -e 's/\[\[ "\$RG_MD" = "2" -o "\$RG_MD" = "3" \]\]/[ "$RG_MD" = "2" -o "$RG_MD" = "3" ]/g' \
               ${D}${sysconfdir}/utopia/service.d/service_misc.sh
    fi

    # Creating symbolic links to install files in specific directory as in legacy builds
    ln -sf /usr/bin/10_firewall ${D}${sysconfdir}/utopia/post.d/10_firewall
    ln -sf /usr/bin/service_multinet_exec ${D}${sysconfdir}/utopia/service.d/service_multinet_exec
    # ln -sf /usr/bin/10_mcastproxy ${D}${sysconfdir}/utopia/post.d/10_mcastproxy
    # ln -sf /usr/bin/10_mldproxy ${D}${sysconfdir}/utopia/post.d/10_mldproxy
    ln -sf /usr/bin/15_igd ${D}${sysconfdir}/utopia/post.d/15_igd
    ln -sf /usr/bin/15_misc ${D}${sysconfdir}/utopia/post.d/15_misc
    ln -sf /usr/bin/02_bridge ${D}${sysconfdir}/utopia/registration.d/02_bridge
    ln -sf /usr/bin/02_forwarding ${D}${sysconfdir}/utopia/registration.d/02_forwarding
    ln -sf /usr/bin/02_ipv4 ${D}${sysconfdir}/utopia/registration.d/02_ipv4
    ln -sf /usr/bin/02_lanHandler ${D}${sysconfdir}/utopia/registration.d/02_lanHandler
    ln -sf /usr/bin/02_multinet ${D}${sysconfdir}/utopia/registration.d/02_multinet
    # ln -sf /usr/bin/02_wan ${D}${sysconfdir}/utopia/registration.d/02_wan
    ln -sf /usr/bin/15_ccsphs ${D}${sysconfdir}/utopia/registration.d/15_ccsphs
    ln -sf /usr/bin/15_ddnsclient ${D}${sysconfdir}/utopia/registration.d/15_ddnsclient
    ln -sf /usr/bin/15_dhcp_server ${D}${sysconfdir}/utopia/registration.d/15_dhcp_server
    ln -sf /usr/bin/15_hotspot ${D}${sysconfdir}/utopia/registration.d/15_hotspot
    ln -sf /usr/bin/15_ssh_server ${D}${sysconfdir}/utopia/registration.d/15_ssh_server
    ln -sf /usr/bin/15_wecb ${D}${sysconfdir}/utopia/registration.d/15_wecb
    ln -sf /usr/bin/20_routing ${D}${sysconfdir}/utopia/registration.d/20_routing
    ln -sf /usr/bin/25_crond ${D}${sysconfdir}/utopia/registration.d/25_crond
    ln -sf /usr/bin/26_potd ${D}${sysconfdir}/utopia/registration.d/26_potd
    ln -sf /usr/bin/33_cosa ${D}${sysconfdir}/utopia/registration.d/33_cosa
    ln -sf /usr/bin/syscfg ${D}${bindir}/syscfg_create
    ln -sf /usr/bin/syscfg ${D}${bindir}/syscfg_destroy
    ln -sf /usr/bin/firewall ${D}/fss/gw/usr/bin/firewall
    ln -sf /usr/bin/GenFWLog ${D}/fss/gw/usr/bin/GenFWLog
    ln -sf /etc/utopia/service.d/log_capture_path.sh ${D}/fss/gw/etc/utopia/service.d/log_capture_path.sh
    ln -sf /etc/utopia/service.d/log_env_var.sh ${D}/fss/gw/etc/utopia/service.d/log_env_var.sh
    ln -sf /usr/bin/syseventd_fork_helper ${D}/fss/gw/usr/bin/syseventd_fork_helper
    ln -sf /usr/sbin/log_start.sh ${D}/fss/gw/usr/sbin/log_start.sh
    ln -sf /usr/sbin/log_handle.sh ${D}/fss/gw/usr/sbin/log_handle.sh
    ln -sf /etc/syslog.conf.utopia ${D}/fss/gw/etc/syslog.conf.utopia
    ln -sf /etc/utopia/service.d/misc_handler.sh ${D}/fss/gw/etc/utopia/service.d/misc_handler.sh
    ln -sf /usr/bin/15_dynamic_dns ${D}${sysconfdir}/utopia/registration.d/15_dynamic_dns
    

    install -m 644 ${WORKDIR}/system_defaults ${D}${sysconfdir}/utopia/
    sed -i -e 's/$BOX_TYPE !=/"$BOX_TYPE" !=/g' ${D}/etc/udhcpc.script

    #Reconfigure the queue of ethernet ports
    install -m 755 ${WORKDIR}/reconfigure_lan_queues.sh ${D}${sysconfdir}/utopia/reconfigure_lan_queues.sh

    #Update reboot reason
    install -m 755 ${WORKDIR}/update_reset_reason.sh ${D}${sysconfdir}/utopia/update_reset_reason.sh
    #Install and start mcast service
    install -d ${D}${sysconfdir}/utopia/mcast
    install -m 644 ${WORKDIR}/mcpd.conf ${D}${sysconfdir}/utopia/mcast/mcpd.conf
    install -m 644 ${WORKDIR}/mcpd_bridge.conf ${D}${sysconfdir}/utopia/mcast/mcpd_bridge.conf
    install -m 755 ${WORKDIR}/mcast_service.inc ${D}${sysconfdir}/utopia/mcast/mcast_service.inc
    install -m 755 ${WORKDIR}/mcast_service_ipv4.sh ${D}${sysconfdir}/utopia/mcast/mcast_service_ipv4.sh
    install -m 755 ${WORKDIR}/mcast_service_ipv6.sh ${D}${sysconfdir}/utopia/mcast/mcast_service_ipv6.sh

    #For minidumps
    install -d ${D}/minidumps
}

FILES:${PN} += " \
    /rdklogs/ \
    /fss/gw/bin/ \
    /fss/gw/usr/bin/ \
    /fss/gw/usr/sbin/ \
    /var/spool/cron/crontabs \
    /fss/gw/etc/utopia/* \
    /etc/utopia/system_defaults \
    /etc/utopia/mcast/* \
    /etc/utopia/reconfigure_lan_queues.sh \
    /minidumps \
"

# 0001-fix-lan-handler-for-rpi.patch contains bash specific syntax which doesn't run with busybox sh
RDEPENDS:${PN} += "bash"

