FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "${@bb.utils.contains('DISTRO_FEATURES', 'cgroup', bb.utils.contains('DISTRO_FEATURES', 'kernel6-6', '', ' file://cgroup_ext_5_4.cfg ', d), '', d)}"
