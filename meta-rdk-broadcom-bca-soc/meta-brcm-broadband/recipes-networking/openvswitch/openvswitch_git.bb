SUMMARY = "OpenvSwitch"
DESCRIPTION = "\
        Open vSwitch is a production quality, multilayer virtual switch \
        licensed under the open source Apache 2.0 license. It is designed \
        to enable massive network automation through programmatic extension, \
        while still supporting standard management interfaces and protocols \
        (e.g. NetFlow, sFlow, SPAN, RSPAN, CLI, LACP, 802.1ag) \
        "

HOMEPAGE = "http://openvswitch.org/"
SECTION = "networking"
LICENSE = "Apache-2.0"

S = "${WORKDIR}/git"
CVE_VERSION = "3.3.9"
PV = "3.3.9"
SRCREV = "1a3fefbcd0b0f70ced621b92e286fef3dffaac09"

LIC_FILES_CHKSUM = "file://LICENSE;md5=1ce5d23a6429dff345518758f13aaeab"
inherit pkgconfig autotools systemd

# This is to take use of bcasdk openvswitch changes, scripts.
# The systemd service is to start or stop ovs service using bcasdk scripts.
DEPENDS:append:class-target = " bcm-userspace"
FILESEXTRAPATHS:prepend := "${THISDIR}/files:${BCASDK_ROOT}/userspace/public/apps/openvswitch:"
SRC_URI += " \
    git://github.com/openvswitch/ovs.git;protocol=https;branch=branch-3.3 \
    file://openvswitch-${CVE_VERSION} \
    file://ovs.service \
    file://scripts \
"
# The patches are not applicable for ovs 3.3.5.
SRC_URI:remove = " \
    file://CVE-2021-36980_fix.patch \
    file://CVE-2022-4337_2.35_fix.patch \
    file://CVE-2023-5366_2.17_fix.patch \
"
DEPENDS += "coreutils-native"
DEPENDS:append:class-target = " virtual/kernel"
DEPENDS:append:class-target = " bridge-utils"
RDEPENDS:${PN} += "util-linux-uuidgen util-linux-libuuid coreutils bash"

EXTRA_OECONF += "--enable-ssl"
PACKAGECONFIG[ssl] = " "
EXTRA_OECONF += "\
        PYTHON=python3 \
        PYTHON3=python3 \
        PERL=${bindir}/perl \
        "
CONFIGUREOPT_DEPTRACK = ""

# The include paths are added for mcast
CFLAGS:append:class-target = " \
    -DCONFIG_BCM_OVS_MCAST \
    -DCONFIG_BCM_OVS \
    -I${S}/include/openvswitch/ \
"
TARGET_LDFLAGS += " \
    -lbcmmcast "

do_configure:prepend:class-target(){
    echo "BCASDK_ROOT:" ${BCASDK_ROOT}
    echo "S:" ${S}
    cp -a ${S}/../openvswitch-${CVE_VERSION}/* ${S}/
    sed -i -e 's/ALL_LOCAL += thread-safety-check/# ALL_LOCAL += thread-safety-check/g' ${S}/Makefile.am
    sed -i -e 's/ALL_LOCAL += dist-hook-git/# ALL_LOCAL += dist-hook-git/g' ${S}/Makefile.am
}

do_install:append(){
    # To install the scripts and update the paths of bins refered by the scripts
    install -m 777 -d ${D}/etc/openvswitch/scripts
    install -m 755 ${S}/../scripts/startopenVS.sh ${D}/etc/openvswitch/scripts
    install -m 755 ${S}/../scripts/stopopenVS.sh ${D}/etc/openvswitch/scripts
    sed -i -e 's+/bin/ovsdb-tool+/usr/bin/ovsdb-tool+g' ${D}/etc/openvswitch/scripts/*
    sed -i -e 's+/bin/ovsdb-server+/usr/sbin/ovsdb-server+g' ${D}/etc/openvswitch/scripts/*
    sed -i -e 's+/bin/ovs-vsctl+/usr/bin/ovs-vsctl+g' ${D}/etc/openvswitch/scripts/*
    sed -i -e 's+/bin/ovs-vswitchd+/usr/sbin/ovs-vswitchd+g' ${D}/etc/openvswitch/scripts/*
    sed -i -e 's+/bin/ovs-appctl+/usr/bin/ovs-appctl+g' ${D}/etc/openvswitch/scripts/*
    sed -i -e 's+/etc/openvswitch/openvswitch/vswitch.ovsschema+/usr/share/openvswitch/vswitch.ovsschema+g' ${D}/etc/openvswitch/scripts/*
    # To install the openvswitch systemd services
    install -d ${D}/${systemd_unitdir}/system/
    install -m 644 ${S}/../ovs.service ${D}/${systemd_unitdir}/system/ovs.service
}

FILES:${PN}:append = " \
    /lib \
    /lib/systemd \
    /lib/systemd/system \
    /lib/systemd/system/ovs.service \
    /etc/openvswitch/scripts/startopenVS.sh \
    /etc/openvswitch/scripts/stopopenVS.sh \
    "
SYSTEMD_SERVICE:${PN} = " \
    ovs.service \
"
