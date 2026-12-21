#
# Common configuration for Broadcom 68880 RDKM platforms
#
require conf/machine/include/brcm-mixed-mode.inc
require conf/machine/include/brcm-bca-common.inc
MACHINEOVERRIDES =. "brcm968880:brcm-pon:brcm-rdpa:"
