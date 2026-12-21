#
# Common configuration for mixed-mode builds
# (where userspace architecture differs from kernel architecture)
#
include ${@ "conf/machine/include/brcm-bca-arm.inc" if d.getVar('PROFILE_ARCH') == 'armhfp' else "conf/machine/include/brcm-bca-aarch64.inc" }

# Add mixed-mode to OVERRIDES if PROFILE_ARCH != PROFILE_KARCH
# This allows recipes to use mixed-mode override for configurations where
# userspace architecture differs from kernel architecture (e.g., 32-bit userspace with 64-bit kernel)
OVERRIDES .= "${@':mixed-mode' if d.getVar('PROFILE_ARCH') != d.getVar('PROFILE_KARCH') else ''}"

