FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += " \
    file://0001-fix-staging-partition-creation.patch \
    file://0004-increase-url-and-filename-buffer-limits.patch \
"

# CORE-1869 BananaPi R4 single-slot SD-card fwupgrade fixes.
#
# Patch numbering is non-contiguous (0001, 0004..0007); 0002/0003 are
# not used in this layer.  The historical numbers are preserved so any
# downstream tracking of pre-existing 0001/0004 patches stays stable.
#
# The fixes are board-specific (single-slot SD-card layout, sgdisk-driven
# WIC parsing, sysrq-b reboot, etc.) so the extra patches and the runtime
# RDEPENDS are scoped to the shared 'bpi4' MACHINEOVERRIDE used by both
# the gateway and AP-extender BananaPi R4 machines (CORE-2354).
SRC_URI:append_bpi4 = " \
    file://0005-fix-firmware-upgrade-single-slot-sysupgrade-caps.patch \
    file://0006-disable-recover-command.patch \
    file://0007-serialize-fwupgrade-download.patch \
"

SRCREV_FORMAT = "fwupgradehal"

# Runtime deps for the BPI-R4 single-slot OTA path:
#  - util-linux-addpart    notify the kernel of new GPT entries (staging)
#  - util-linux-mountpoint  concurrency guard in fwupgrade_hal_download()
# Neither ships in the default BusyBox build, so pull them in explicitly.
RDEPENDS:${PN}:append_bpi4 = " util-linux-addpart util-linux-mountpoint"
