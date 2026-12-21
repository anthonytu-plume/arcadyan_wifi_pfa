#
# Top level makefile for bstorm.
# It will decide whether to call Makefile(fullsrc) or Makefile.binaryonly
# Try to put most of the BCM/BDK build system logic here, so that the lower
# makefiles can be more generic.
#

default: install


ifeq ($(BCM_MODULAR_BUILD),)
  # Old way: infer location of make.common based on pwd.
  CURR_DIR := $(shell pwd)
  BUILD_DIR:=$(subst /packages, /packages,$(CURR_DIR))
  BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
  include $(BUILD_DIR)/make.common
else
  # New Modular Build way: EXT_BUILD_DIR must be set.
  # Also point BUILD_DIR to EXT_BUILD_DIR
  BUILD_DIR := $(EXT_BUILD_DIR)
  include $(EXT_BUILD_DIR)/make.common
endif

ifneq ($(RDK_BUILD),)
default_kmod: bstorm_kmod
default_app: bstorm_app
endif


export ARCH USER_ARCH KERNEL_ARCH CFLAGS BCM_LD_FLAGS BCM_RPATH_LINK_OPTION BCM_LIB_PATH
export LIB_INSTALL_DIR HEADER_INSTALL_DIR KERNEL_DIR PROFILE_DIR
export TOOLCHAIN_VER TOOLCHAIN_INCLUDE_DIR TOOLCHAIN_SYSROOT KTOOLCHAIN
export BUILD_BCM_BSTORM

ifneq ($(wildcard Makefile.fullsrc),)

include Makefile.fullsrc

# After a build for a specific PROFILE has been done, save binaries and delete
# all source code in preparation for a consumer binaryonly release.
# This target will be called from do_consumer_release.
CONSUMER_RELEASE_BINARYONLY_PREPARE: save_binaries
	$(MAKE) -f Makefile.fullsrc binaryonly_distclean

else

include Makefile.binaryonly

endif
