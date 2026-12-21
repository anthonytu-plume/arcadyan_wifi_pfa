FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI += " file://0001-add-wl2-default-values.patch"
SRC_URI:append:onewifi = " file://0002-wl2-default-values-wpa3-personal.patch;apply=no"

post_mpatch() {
    :
}

post_mpatch:append:onewifi() {
   cd ${WORKDIR}
   patch -p1 < 0002-wl2-default-values-wpa3-personal.patch
}

do_patch[postfuncs] += " post_mpatch"

