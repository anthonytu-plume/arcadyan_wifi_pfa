EXTRA_OECONF:remove:kirkstone = " --with-ccsp-platform=bcm --with-ccsp-arch=arm "

DEPENDS += "rbus"
LDFLAGS += " -lrbus "
CFLAGS  += " -isystem${STAGING_INCDIR}/rbus -I${STAGING_INCDIR}/rtmessage "
LDFLAGS += " -lrbuscore "
