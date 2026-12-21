#
# Common configuration for Broadcom 68580 RDKM platforms
#
require conf/machine/include/brcm-mixed-mode.inc
require conf/machine/include/brcm-bca-common.inc
MACHINEOVERRIDES =. "brcm968580:brcm-pon:brcm-rdpa:"
