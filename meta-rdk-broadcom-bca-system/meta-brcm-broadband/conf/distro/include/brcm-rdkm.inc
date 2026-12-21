# Default target image configuration
MACHINE_IMAGE_NAME = "${MACHINE}"
OEM_IMAGE_TYPE += "squashfs"
#OEM_IMAGE_TYPE += "ubifs"

# Default preferred provider configuration for Broadcom proprietary components
PREFERRED_PROVIDER_virtual/brcm-pm = "broadcom-pm-bin"
PREFERRED_PROVIDER_virtual/brcm-custotp = "broadcom-custotp-bin"
PREFERRED_PROVIDER_virtual/brcm-moca = "broadcom-mocadriver-bin"
PREFERRED_PROVIDER_virtual/brcm-netxl = "broadcom-netxl-bin"

# Default preferred provider configuration for HAL components
PREFERRED_PROVIDER_hal-cm = "hal-cm-broadcom"
PREFERRED_PROVIDER_hal-dhcpv4c = "hal-dhcpv4c-broadcom"
PREFERRED_PROVIDER_hal-epon = "hal-epon-broadcom"
PREFERRED_PROVIDER_hal-ethsw = "hal-ethsw-broadcom"
PREFERRED_PROVIDER_hal-gwprovappabs = "hal-gwprovappabs-broadcom"
PREFERRED_PROVIDER_hal-mso_mgmt = "hal-mso-mgmt-broadcom"
PREFERRED_PROVIDER_hal-mta = "hal-mta-broadcom"
PREFERRED_PROVIDER_hal-platform = "hal-platform-broadcom"

# Default preferred version configuration
#PREFERRED_VERSION_smcroute = "2.3.1"

# Default BBMASK configuration
# We don't inherit the BSP and kernel recipes in meta-rdk-soc-broadcom-broadband layer.
BBMASK .= "|meta-rdk-soc-broadcom-broadband/meta-brcm93390/recipes-bsp/"
BBMASK .= "|meta-rdk-soc-broadcom-broadband/meta-brcm93390/recipes-extended/systemdint/"
BBMASK .= "|meta-rdk-soc-broadcom-broadband/meta-brcm93390/recipes-kernel/"
BBMASK .= "|meta-rdk-soc-broadcom-broadband/meta-brcm-broadband/recipes-bsp/"
BBMASK .= "|meta-rdk-soc-broadcom-broadband/meta-brcm-broadband/recipes-extended/systemdint/"
BBMASK .= "|meta-rdk-soc-broadcom-broadband/meta-brcm-broadband/recipes-kernel/"

# Additional BBMASK
BBMASK .= "|meta-rdk-ext/recipes-kernel/linux"

# Use brcmexternalsrc, instead of externalsrc
include brcm-externalsrc.inc
#INHERIT += "externalsrc"

# Default local open source package mirror server configuration
include conf/distro/include/brcm-opensource-mirror.inc

# Broadcom internal development overridings, if exists.
include override-internal/brcm-rdkm-internal.inc
