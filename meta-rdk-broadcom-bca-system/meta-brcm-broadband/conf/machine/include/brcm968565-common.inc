#
# Common configuration for Broadcom 68565 RDKM platforms
#
require conf/machine/include/brcm-mixed-mode.inc
require conf/machine/include/brcm-bca-common.inc
MACHINEOVERRIDES =. "brcm968565:brcm-pon:brcm-rdpa:"
