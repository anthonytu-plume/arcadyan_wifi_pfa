SUMMARY = "plume-fsm user role (CAP_NET_ADMIN) for the privileged Plume LCM container"
DESCRIPTION = "Adds a default Users.Role 'plume-fsm' with CAP_NET_ADMIN and allows it \
in the generic sandbox at boot. TEST BOARDS ONLY until Plume/security approve \
privileged operation of the container."
LICENSE = "CLOSED"

SRC_URI = " \
    file://09-plume-fsm-role.odl \
    file://lcm-fsm-role.sh \
    file://lcm-fsm-role.service \
"

inherit systemd

SYSTEMD_SERVICE:${PN} = "lcm-fsm-role.service"
SYSTEMD_AUTO_ENABLE = "enable"

do_install() {
    install -d ${D}${sysconfdir}/amx/tr181-usermanagement/tr181-usermanagement_defaults.d
    install -m 0644 ${WORKDIR}/09-plume-fsm-role.odl \
        ${D}${sysconfdir}/amx/tr181-usermanagement/tr181-usermanagement_defaults.d/09-plume-fsm-role.odl

    install -d ${D}${libexecdir}
    install -m 0755 ${WORKDIR}/lcm-fsm-role.sh ${D}${libexecdir}/lcm-fsm-role.sh

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/lcm-fsm-role.service ${D}${systemd_system_unitdir}/lcm-fsm-role.service
    sed -i -e 's,@LIBEXEC@,${libexecdir},g' ${D}${systemd_system_unitdir}/lcm-fsm-role.service
}

FILES:${PN} += " \
    ${sysconfdir}/amx/tr181-usermanagement/tr181-usermanagement_defaults.d/09-plume-fsm-role.odl \
    ${libexecdir}/lcm-fsm-role.sh \
    ${systemd_system_unitdir}/lcm-fsm-role.service \
"

RDEPENDS:${PN} += "tr181-usermanagement"
