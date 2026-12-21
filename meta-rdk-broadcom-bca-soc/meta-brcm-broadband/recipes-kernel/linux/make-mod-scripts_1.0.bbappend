#this is required only if kernel build S=B, and currently
#does not perform well if using kernel from sstate cache
do_configure:prepend() {
	make -C ${STAGING_KERNEL_DIR} ARCH=${ARCH} mrproper
}
