SRC_URI:append = " \
    ${CMF_GIT_ROOT}/rdkb/devices/raspberrypi/sysint;module=.;protocol=${CMF_GIT_PROTOCOL};branch=${CMF_GIT_BRANCH};destsuffix=git/devicerpi;name=sysintdevicerpi \
"
SRCREV = "${AUTOREV}"

FILESEXTRAPATHS:prepend := "${THISDIR}:"

SRC_URI:append = " \
    file://device.properties \
    file://0001-brcm-log-upload.patch \
    "

do_install:append() {
    install -m 644 ${WORKDIR}/device.properties ${D}${sysconfdir}/device.properties
    #Install StartDCM.sh from /device and DCMscript.sh from devicerpi 
    install -m 0755 ${S}/device/lib/rdk/StartDCM.sh ${D}${base_libdir}/rdk
    install -m 0755 ${S}/devicerpi/lib/rdk/DCMscript.sh ${D}${base_libdir}/rdk
    rm ${D}/rdklogger/DCMscript.sh

    install -m 0755 ${S}/getpartnerid.sh ${D}${base_libdir}/rdk
    install -m 0755 ${S}/getaccountid.sh ${D}${base_libdir}/rdk
    install -m 0755 ${S}/utils.sh ${D}${base_libdir}/rdk
    sed -i '/source \/etc\/waninfo.sh/a source /etc/log_timestamp.sh' ${D}${base_libdir}/rdk/utils.sh
    sed -i '/\/etc\/utopia\/service.d\/log_capture_path.sh/,+2d' ${D}${base_libdir}/rdk/utils.sh
    rm ${D}/rdklogger/utils.sh
}

#(1) meta-rdk-broadband/recipes-rdkb/sysint-broadband/sysint-broadband.bb
#(2) meta-cmf-raspberrypi/recipes-rdkb/sysint-broadband/sysint-broadband.bbappend
#because (1) defines multiple SRC_URI it is mandatory to define SRCREV_FORMAT.
#(2) we defines it, but we mask this append.  
#redfine it here
SRCREV_FORMAT = "sysintdevice_sysintbroadband"
