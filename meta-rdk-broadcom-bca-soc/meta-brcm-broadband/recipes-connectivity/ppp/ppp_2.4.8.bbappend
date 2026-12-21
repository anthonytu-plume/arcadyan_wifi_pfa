DEPENDS += " nanomsg"

FILESEXTRAPATHS:prepend := "${THISDIR}:"

SRC_URI:append = " \
    file://brcm_sync-ipc-msg-payload-structure.patch \
    file://brcm_ppp_over_atm.patch \
    file://brcm_ppp_set_lower_dev.patch \
"
