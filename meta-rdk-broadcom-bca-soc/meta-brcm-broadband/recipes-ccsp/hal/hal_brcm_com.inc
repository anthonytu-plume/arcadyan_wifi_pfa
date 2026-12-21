
DEPENDS += "halinterface bcm-userspace"
do_unpack[deptask] = "do_deploy"

CFLAGS:append = " -I=${includedir}/ccsp "
CFLAGS:append = " -D_PLATFORM_BCM_BROADBAND_ -DRDK_BUILD "

