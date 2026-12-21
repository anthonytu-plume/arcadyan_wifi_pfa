# Default OpenBFC configuration

# OpenBFC version
OPENBFC_VER ?= "20.1"

# OPENBFC_ENG_TAG is an additional tag for an engineering release like ER1/ER2.
# It should be cleared in the final/official release.
OPENBFC_ENG_TAG ?= "ER2"

# OpenBFC package server
# By default, OPENBFC_PACKAGE_SERVER is defined as "file://".
# So you'll need to copy all OpenBFC packages to downloads/ directory manually.
# But if you have a local file server, you can use your server.
# For example,
#   OPENBFC_PACKAGE_SERVER ?= "http://your_server.com/openbfc/"
OPENBFC_PACKAGE_SERVER ?= "file://"

# OpenBFC SDK
OPENBFC_SDK_BASE_DIR ?= "rbb_lattice"
OPENBFC_SDK_SRC_URI ?= "${OPENBFC_PACKAGE_SERVER}OpenBFC_${OPENBFC_VER}${OPENBFC_ENG_TAG}_lattice.tar.gz;name=openbfcsdk"
SRC_URI[openbfcsdk.md5sum] ?= "2254badc973228a0104b1da0c07b5106"
SRC_URI[openbfcsdk.sha256sum] ?= "e3211c19e1a28b5f6923ac006423b620f5e73fb8bbd664a99f5823c1e83cedcd"

# OpenBFC Kernel
OPENBFC_KERNEL_BASE_DIR ?= "rbb_lattice/linux-${PREFERRED_VERSION_rglinux}"
OPENBFC_KERNEL_SRC_URI ?= "${OPENBFC_PACKAGE_SERVER}OpenBFC_${OPENBFC_VER}${OPENBFC_ENG_TAG}_lattice.tar.gz;name=openbfckernel"
SRC_URI[openbfckernel.md5sum] ?= "2254badc973228a0104b1da0c07b5106"
SRC_URI[openbfckernel.sha256sum] ?= "e3211c19e1a28b5f6923ac006423b620f5e73fb8bbd664a99f5823c1e83cedcd"

# OpenBFC prebuilt
OPENBFC_PREBUILT_BASE_DIR ?= "prebuilt"
OPENBFC_PREBUILT_SRC_URI ?= "${OPENBFC_PACKAGE_SERVER}broadcom_RLS_${OPENBFC_VER}${OPENBFC_ENG_TAG}_${BRCM_CHIP}.tgz;subdir=prebuilt;name=openbfcprebuilt"
SRC_URI[openbfcprebuilt.md5sum] ?= "cb512e322cbb9adf292618e9fe604e8c"
SRC_URI[openbfcprebuilt.sha256sum] ?= "b6bdc2902cee57181a561ca6c00b829d239b593dba32a2b4f470cd1f47c3a157"

# OpenBFC CM
OPENBFC_CM_BASE_DIR ?= "cm/rbb_cm"
OPENBFC_CM_SRC_URI ?= "${OPENBFC_PACKAGE_SERVER}OpenBFC_${OPENBFC_VER}${OPENBFC_ENG_TAG}_cxc_docsis${CM_DOCSIS_VER}.tar.gz;name=openbfccm"
SRC_URI[openbfccm.md5sum] ?= "68f244871c01ab22d66f024a24f6ee59"
SRC_URI[openbfccm.sha256sum] ?= "8c6dc8f56e640c56dc51ad146196d10fb6edccdb2bcc26eeaf4ef555d6ab5206"

# OpenBFC CM tools
OPENBFC_CMTOOLS_BASE_DIR ?= "tools"
OPENBFC_CMTOOLS_SRC_URI ?= "${OPENBFC_PACKAGE_SERVER}OpenBFC_${OPENBFC_VER}${OPENBFC_ENG_TAG}_tools.tar.gz;name=openbfccmtools"
SRC_URI[openbfccmtools.md5sum] ?= "2903be96e18ab6728b515f89ceccafd2"
SRC_URI[openbfccmtools.sha256sum] ?= "1011d74d69de55b976134ee4665ef6d0ef4e8c1e772d8954d7294d8623ffe36f"
