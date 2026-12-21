#
# Common configuration for Broadcom 68360 RDKM platforms
#
require conf/machine/include/brcm-mixed-mode.inc
require conf/machine/include/brcm-bca-common.inc
MACHINEOVERRIDES =. "brcm968360:brcm-pon:brcm-rdpa:"
