SUMMARY = "Preload the Plume LCM container image into rlyeh read-only stores"
DESCRIPTION = "Converts an OCI archive into the layout rlyeh expects under \
ROImageLocation (/usr/rlyeh/images) and ROStorageLocation (/usr/rlyeh/blobs). \
On first boot (no /data/lcm/rlyeh_onboarded) rlyeh copies the image dirs to \
/lcm/rlyeh/images and symlinks the blobs into /lcm/rlyeh/blobs."
LICENSE = "CLOSED"

# unpack=0: keep the archive as-is, it is extracted in do_install
SRC_URI = " \
    file://lcm-pfa-fla-app_master-9.tar;unpack=0 \
    file://convert-index.py \
"
S = "${WORKDIR}"

DEPENDS += "python3-native"

LCM_OCI_ARCHIVE ?= "lcm-pfa-fla-app_master-9.tar"
LCM_IMAGE_DIR   ?= "lcm-pfa-fla-app"
# UUID that Device.SoftwareModules.InstallDU() will use for this DU. It must be an
# RFC 4122 version 5 UUID. The DUID stored in index.json is derived from it:
#   DUID = uuid5(LCM_IMAGE_UUID, LCM_IMAGE_EE)
LCM_IMAGE_UUID  ?= "17cbaa3c-f1b8-5d93-8698-3d26e68d6fe3"
# name of the execution environment (sandbox) the DU runs in
LCM_IMAGE_EE    ?= "generic"
LCM_IMAGE_TITLE ?= "lcm-pfa-fla-app"
LCM_IMAGE_VENDOR ?= "Plume"
LCM_IMAGE_DESCRIPTION ?= ""
LCM_IMAGE_URI   ?= "docker://artifactory-development.shared.us-west-2.aws.plume.tech/lcm-master/lcm-pfa-fla-app:master-9"
# also ship the raw archive (uses ~10MB of rootfs)
LCM_PRELOAD_KEEP_TAR ?= "0"

do_install() {
    ocidir=${WORKDIR}/oci-extracted
    rm -rf ${ocidir}
    install -d ${ocidir}
    tar -xf ${WORKDIR}/${LCM_OCI_ARCHIVE} -C ${ocidir}

    [ -f ${ocidir}/index.json ] && [ -f ${ocidir}/oci-layout ] && [ -d ${ocidir}/blobs/sha256 ] || \
        bbfatal "${LCM_OCI_ARCHIVE} is not a valid OCI layout"

    imgdir=${D}/usr/rlyeh/images/${LCM_IMAGE_DIR}
    install -d ${imgdir} ${D}/usr/rlyeh/blobs/sha256
    install -m 0644 ${ocidir}/oci-layout ${imgdir}/oci-layout
    install -m 0644 ${ocidir}/index.json ${imgdir}/index.json

    # title/vendor/description come from the manifest blob (like a real pull);
    # the LCM_IMAGE_* values below are only fallbacks
    python3 -I ${WORKDIR}/convert-index.py ${ocidir} ${imgdir}/index.json \
        "${LCM_IMAGE_UUID}" "${LCM_IMAGE_EE}" "${LCM_IMAGE_URI}" "${LCM_IMAGE_TITLE}" \
        "${LCM_IMAGE_VENDOR}" "${LCM_IMAGE_DESCRIPTION}"

    for f in ${ocidir}/blobs/sha256/*; do
        install -m 0644 $f ${D}/usr/rlyeh/blobs/sha256/$(basename $f)
    done

    if [ "${LCM_PRELOAD_KEEP_TAR}" = "1" ]; then
        install -d ${D}${datadir}/lcm/images
        install -m 0644 ${WORKDIR}/${LCM_OCI_ARCHIVE} ${D}${datadir}/lcm/images/
    fi
}

FILES:${PN} += "/usr/rlyeh ${datadir}/lcm"
