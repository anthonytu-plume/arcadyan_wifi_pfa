#
# Common configuration for Broadcom 68370 RDKM platforms
#
require conf/machine/include/brcm-mixed-mode.inc
require conf/machine/include/brcm-bca-common.inc
MACHINEOVERRIDES =. "brcm968370:brcm-pon:brcm-rdpa:"
