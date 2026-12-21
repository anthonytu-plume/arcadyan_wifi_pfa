
RDEPENDS_packagegroup-rdk-oss-broadband:append = "${@bb.utils.contains('DISTRO_FEATURES', 'BAS', ' basclient-epon', '', d)}"

