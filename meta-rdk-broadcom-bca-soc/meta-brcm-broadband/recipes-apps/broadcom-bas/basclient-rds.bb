SUMMARY = "Broadcom BAS Client Rds"
SECTION = "apps"
LICENSE = "CLOSED"

python __anonymous() {
    if d.getVar('BCASDK_CONSUMER'):
        raise bb.parse.SkipRecipe("bas_client_rds sources are not available in the consumer SDK")
}

inherit cmake
inherit autotools

# Additional dependency configuration
DEPENDS +=  "basd cjson libuv uriparser"
RDEPENDS:${PN} += "cjson libuv uriparser"

# SRC_URI configuration
FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}/userspace/private/apps/:"
S = "${WORKDIR}/bas_client_rds"
SRC_URI += "file://bas_client_rds;"
SRC_URI += "file://autoconf;"

# Systemd service configuration

# Task configuration
python do_unpack:append() {
    import os
    import shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)
    for filename in os.listdir(src_path):
        shutil.copy(src_path+filename, dest_path)
    os.remove(dest_path+'/Makefile')
}

