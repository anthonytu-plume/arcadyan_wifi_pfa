require ccsp_common_brcm.inc
inherit systemd

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://CcspMtaAgent.xml.patch \
    file://cosa_x_cisco_com_mta_apis.c.patch \
    file://cosa_x_cisco_com_mta_apis.h.patch \
    file://cosa_x_cisco_com_mta_dml.h.patch \
    file://cosa_x_cisco_com_mta_dml.c.patch \ 
"

# In the full SDK, the bcm_voice_hal and bcm_generic_hal source dirs hold the
# public headers (bcm_mta_hal.h, bcm_voice_sys_hal.h, bcm_generic_voice_hal.h,
# bcm_generic_hal.h) that ccsp-mta-agent includes.  do_consumer_release deletes
# the *.h files from these dirs during the binary-only release, but stages the
# same headers into an include/ subdirectory that survives the strip.  Both
# include paths are added so a single bbappend works for full and consumer.
CFLAGS:append = " \
    -I${STAGING_KERNEL_DIR}/userspace/private/libs/bcm_voice_hal \
    -I${STAGING_KERNEL_DIR}/userspace/private/libs/bcm_voice_hal/include \
    -I${STAGING_KERNEL_DIR}/packages/common/mgmt/bcm_generic_hal \
    -I${STAGING_KERNEL_DIR}/packages/common/mgmt/bcm_generic_hal/include \
    -I${STAGING_KERNEL_DIR}/userspace/public/include \
    -I${STAGING_KERNEL_DIR}/userspace/public/include/linux \
"
