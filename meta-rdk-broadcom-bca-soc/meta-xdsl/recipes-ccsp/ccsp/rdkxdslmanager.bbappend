FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://0002-brcm-fixAtmLinkCreationIssues.patch \
"

