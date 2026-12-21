DESCRIPTION = "Broadcom test recipe"
LICENSE = "CLOSED"
PROVIDES = "testrecipe"
SRC_URI += "file://allfiles"


do_compile () {
# currrent directory is ${WORKDIR}/build
    echo WORKDIR ${WORKDIR}
    echo STAGING_KERNEL_DIR ${STAGING_KERNEL_DIR}
    echo STAGING_DATADIR ${STAGING_DATADIR}
    echo RDK_PROJECT_ROOT_PATH ${RDK_PROJECT_ROOT_PATH}
    echo PREFIX_FOLDER ${PREFIX_FOLDER}
    echo COMBINED_ROOT ${COMBINED_ROOT}
    echo PATH_NATIVE ${PATH_NATIVE}
    echo S ${S}
    echo B ${B}
}
