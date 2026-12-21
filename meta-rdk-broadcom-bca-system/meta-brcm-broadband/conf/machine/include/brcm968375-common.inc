#
# Common configuration for Broadcom 68375 RDKM platforms
#
require conf/machine/include/brcm-mixed-mode.inc
require conf/machine/include/brcm-bca-common.inc
MACHINEOVERRIDES =. "brcm968375:brcm-pon:brcm-rdpa:"
