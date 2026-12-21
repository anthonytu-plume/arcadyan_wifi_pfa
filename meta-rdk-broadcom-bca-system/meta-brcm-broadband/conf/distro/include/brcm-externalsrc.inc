# Disable using externalsrc
INHERIT_remove = "externalsrc"

# Inherit brcmexternalsrc instead
INHERIT += "brcmexternalsrc"

# BRCMEXTERNALSRC components
BRCMEXTERNALSRC_pn-hal-cm-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-dhcpv4c-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-ethsw-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-gwprovappabs-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-moca-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-mso-mgmt-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-mta-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-hal-platform-broadcom += "rdkb/devices/broadcom/hal/common"
BRCMEXTERNALSRC_pn-halinterface += "rdkb/devices/broadcom/hal/common:git/soc"
BRCMEXTERNALSRC_pn-broadcom-ccsp-hal-test += "rdkb/devices/broadcom/hal/test"
