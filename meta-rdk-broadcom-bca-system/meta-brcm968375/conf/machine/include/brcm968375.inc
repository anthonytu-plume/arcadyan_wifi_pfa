# Machine configuration
include conf/machine/include/brcm968375-common.inc

# MoCA configuration
# Include brcm-moca*.inc, if you want to enable MoCA
##include conf/machine/include/brcm-moca-1150.inc

# NetXL configuration
# Include brcm-netxl.inc, if you want to enable Broadcom NetXL driver
#include conf/machine/include/brcm-netxl.inc

# CM image build configuraion
# Include brcm-cm-build.inc, if you want to build a CM DOCSIS image from source code.
#include conf/distro/include/brcm-cm-build.inc

# OpenBFC configuration
# Please include the default or your own OpenBFC configuration file here.
include conf/distro/include/openbfc-bca-1.0-package.inc
