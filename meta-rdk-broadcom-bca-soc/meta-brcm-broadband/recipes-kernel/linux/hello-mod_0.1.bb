SUMMARY = "Example of how to build an external Linux kernel module"
DESCRIPTION = "${SUMMARY}"
LICENSE = "GPL-2.0-only"
LIC_FILES_CHKSUM = "file://COPYING;md5=12f884d2ae1ff87c09e5b7ccc2c4ca7e"

inherit module

SRC_URI = "file://Makefile \
           file://hello.c \
           file://COPYING \
          "

S = "${WORKDIR}"

# The inherit of module.bbclass will automatically name module packages with
# "kernel-module-" prefix as required by the oe-core build environment.

RPROVIDES:${PN} += "kernel-module-hello"

#problem: this requires as populated STAGING_KERNEL_DIR.
#if sstate cache is used for kernel, then building the external module
#will call a rebuild of the kernel. but, make-mod-scripts.bbappend will
#call mrproper in the middle of the kernel build. When kernel source and build
#directory are the same - this causing a kernel build fail
