FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://0001-to-fix-the-inaccordance-with-datamodel-definition.patch \
    file://0002-to-avoid-data-initialize-loop.patch \
    file://0003-dead-lock-between-get-and-event.patch \
"

# To generate the data model with WAN_MANAGER_UNIFICATION_ENABLED enabled
do_compile:prepend () {
    # XGS-PON according to G.9807.1
    sed -i 's/XGS-PON2(3)/XGS-PON(3)/g'  ${S}/config/RdkGponManager.xml
    if ${@bb.utils.contains('DISTRO_FEATURES', 'WanManagerUnificationEnable', 'true', 'false', d)}; then
        sed -i '2i <?define WAN_MANAGER_UNIFICATION_ENABLED=True?>' ${S}/config/RdkGponManager.xml
    fi
}

EXTRA_OECONF:remove:kirkstone = " --with-ccsp-platform=bcm --with-ccsp-arch=arm "
LDFLAGS += "-lsecure_wrapper"
