require ccsp_common_brcm.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

CFLAGS += " -DDHCPV4_CLIENT_UDHCPC -DDHCPV6_CLIENT_DIBBLER -DUDHCPC_RUN_IN_BACKGROUND "
CFLAGS:remove:aarch64 = " -Werror "
LDFLAGS:append:aarch64 = " -lutctx"

SRC_URI:append = " \
    file://0002-dibbler-prepare-cfg.patch \
    file://0003-update-duid-config-for-pppoe-itf.patch \
    file://0004-add-pktcbl-options-for-dhcpv4c.patch \
    file://0005-add-pktcbl-options-for-dibbler-client.patch \
    file://dhcp_client_utils_brcm.c \
"

do_configure:prepend(){
    echo "Broadcom's utilities for dhcp"
    cp -a ${S}/../dhcp_client_utils_brcm.c ${S}/source/dhcp_client_utils/
}
