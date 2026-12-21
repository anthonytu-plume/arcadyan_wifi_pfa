
DEPENDS += "${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', 'bcm-userspace', '', d)}"
do_unpack[deptask] = "do_deploy"

FILESEXTRAPATHS:prepend := "${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', \
    '${BCASDK_ROOT}/userspace/public/apps/iperf3:', '', d)}"
SRC_URI:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', \
    ' file://iperf-3.20.patch', '', d)}"
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', \
    '-DCONFIG_BCM_SPDTEST -DHAVE_TCP_DISCARD', '', d)}"
LDFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', \
    '-lbcm_spdt -lbdmf -lbcm_util -lgen_util -lsys_util', '', d)}"

# Ensure Broadcom's patched tcp.h (with TCP_DISCARD) is found first
python () {
    if bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', True, False, d):
        target_arch = d.getVar('TARGET_ARCH')
        arch_dir = 'aarch64' if target_arch == 'aarch64' else 'arm'
        soc_profile = d.getVar('BRCM_SOC_PROFILE')
        recipe_sysroot = d.getVar('RECIPE_SYSROOT')

        bcm_include = recipe_sysroot + '/bcm-config/targets/' + soc_profile \
            + '/fs.build/kernel/' + arch_dir + '/include'

        # Prepend to ensure BCM headers are found first
        d.prependVar('CFLAGS', '-I' + bcm_include + ' ')
        d.prependVar('CXXFLAGS', '-I' + bcm_include + ' ')
}
