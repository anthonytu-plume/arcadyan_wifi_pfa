
RDEPENDS:packagegroup-rdk-oss-broadband:append = " \
    crda \
    ebtables \
    tcpdump \
    ppp \
    rp-pppoe \
    ethtool \
    iproute2-tc \
    ntfs-3g \
    mmc-utils \
    pciutils \
    conntrack-tools \
"

# Consumer SDK: basd/basclient-rds proprietary sources are not available
RDEPENDS:packagegroup-rdk-oss-broadband:append = " \
    bcm-userspace \
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'basd basclient-rds'} \
"

RDEPENDS:packagegroup-rdk-oss-broadband:append = "\
    ${@bb.utils.contains('DISTRO_FEATURES', 'OVS', ' openvswitch', '', d)} \
    ${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', ' iperf3','', d)} \
    ${@bb.utils.contains('DISTRO_FEATURES', 'BAS', ' basclient-power','', d)} \
    ${@bb.utils.contains('BCM_OPTEE', 'y', ' bcm-bootloader libp11 opensc','', d)}"

RDEPENDS:packagegroup-rdk-oss-broadband:append:brcm-pon:brcm-rdpa = \
    "${@bb.utils.contains('DISTRO_FEATURES', 'BAS', ' basclient-rdpa','', d)}"
RDEPENDS:packagegroup-rdk-oss-broadband:append = "${@ \
    ' basclient-eye' if \
    bb.utils.contains('DISTRO_FEATURES', 'BAS', True, False, d) and \
    d.getVar('BUILD_SERDES_VI') == 'y' \
    else '' \
}"

# remove mtd-utils-ubifs and let BUILD_MTDUTILS from profile decide
RDEPENDS:${PN}:remove = "mtd-utils-ubifs"

# systemd-analyze tool is taken for debug purpose
RDEPENDS_packagegroup-rdk-oss-broadband:append = " systemd-analyze"

RDEPENDS_packagegroup-rdk-oss-broadband:remove:aarch64 = "alljoyn"
