BCA_RDKB_VER = "7.0.0"

# Default Broadcom RDKM configuration
require conf/distro/include/brcm-rdkm.inc
require conf/distro/include/brcm-rdkb.inc

# Linux Kernel configuration
PREFERRED_PROVIDER_virtual/kernel = "ngbca"
PREFERRED_VERSION_ngbca = "6.18"
KERNEL_IMAGETYPE = "vmlinux"
KERNEL_ALT_IMAGETYPE = ""
KERNEL_IMAGE_STRIP_EXTRA_SECTIONS = ".comment"
MACHINE_EXTRA_RRECOMMENDS += "kernel-modules"



# use RPI lighttpd version
#PREFERRED_VERSION_lighttpd = "1.4.39"

# Console configuration
SERIAL_CONSOLE = "115200 ttyS0"
USE_VT = "0"

# Machine overrides configuration
MACHINEOVERRIDES .= ":bcm3390:broadband"

# Machine feature configuration
MACHINE_FEATURES = "screen usbhost"
MACHINE_FEATURES_BACKFILL_CONSIDERED += "rtc"

# OpenBFC platform configuration
RGPROFILE = "93390MWVG"
RGPLAT = "3390b0"
#BRCM_CHIP = "3390"
CM_DOCSIS_VER = "3.1"
LATTICE_TARGET = "3390b0"
LATTICE_RPC_INCLUDED = "n"
LATTICE_NONVOLUPGRADE_INCLUDED = "n"
LATTICE_NV2XML_INCLUDED = "n"
LATTICE_XML2NV_INCLUDED = "n"

# Common 3390 package configuration
#MACHINE_EXTRA_RDEPENDS += "broadcom-bdmfshell"
#MACHINE_EXTRA_RDEPENDS += "broadcom-boltcrc"
#MACHINE_EXTRA_RDEPENDS += "broadcom-boltenv"
#MACHINE_EXTRA_RDEPENDS += "broadcom-bootassist"
#MACHINE_EXTRA_RDEPENDS += "broadcom-hcs32"
#MACHINE_EXTRA_RDEPENDS += "broadcom-itcrpc"
#MACHINE_EXTRA_RDEPENDS += "broadcom-lattice"
#MACHINE_EXTRA_RDEPENDS += "broadcom-lattice-cli"
#MACHINE_EXTRA_RDEPENDS += "broadcom-mboxassist"
#MACHINE_EXTRA_RDEPENDS += "broadcom-rgdriver"
#MACHINE_EXTRA_RDEPENDS += "broadcom-rnonvol"
#MACHINE_EXTRA_RDEPENDS += "broadcom-rprogramstore"
#MACHINE_EXTRA_RDEPENDS += "virtual/brcm-pm"
#MACHINE_EXTRA_RDEPENDS += "virtual/brcm-custotp"
