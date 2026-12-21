inherit brcm_utilities
inherit wifi_util

# Consumer SDK: after the rootfs is assembled, overwrite each CONSUMER_FILES binary with its
# arch-specific .shipped version from WIFI_CONSUMER_DIR.  Only fires when BCASDK_CONSUMER is set
# (build-consumer); no-op in full-source builds.  No bconsumer override needed.
ROOTFS_POSTPROCESS_COMMAND:append = " do_bcmrdk_consumer_overwrite; "

do_bcmrdk_consumer_overwrite() {
    if [ -n "${BCASDK_CONSUMER}" ]; then
        for name in ${CONSUMER_FILES}; do
            local prefix="${name}_${TARGET_ARCH}"
            local rel_dir=$(brcm_find_file ${WIFI_CONSUMER_DIR} "$prefix")
            if [ -z "$rel_dir" ]; then
                bbwarn "Consumer file $prefix* not found under ${WIFI_CONSUMER_DIR}"
                continue
            fi
            install -d ${IMAGE_ROOTFS}/$rel_dir
            brcm_install ${WIFI_CONSUMER_DIR}/$rel_dir ${IMAGE_ROOTFS}/$rel_dir "$prefix.shipped" "$name"
        done
    fi
}
