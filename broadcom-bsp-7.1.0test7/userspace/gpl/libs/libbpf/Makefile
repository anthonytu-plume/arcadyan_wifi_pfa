all dynamic install: conditional_build

LIB = libbpf
#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))



include $(BUILD_DIR)/make.common

SHARED_LIBS = $(LIB)*.so*

# BRCM_SUPPORTS_MULTIARCH_BUILD
ARCH                  := $(PROFILE_ARCH)
LOCAL_BUILD_SUBDIR    := objs/$(ARCH)
PREFIX = $(BCM_FSBUILD_DIR)/gpl
ALLOWED_INCLUDE_PATHS := -I . \
                         -I $(BCM_FSBUILD_DIR)/include \
                         -I $(BCM_FSBUILD_DIR)/gpl/include \
                         -I $(BCM_FSBUILD_DIR)/public/include
export ARCH CFLAGS 
# Final location of LIB for system image.  Only the BRCM build system needs to
# know about this.
FINAL_LIB_INSTALL_DIR := $(BCM_FSINSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
.PHONY: conditional_build

ifneq ($(strip $(BUILD_LIBBPF) $(BUILD_BPFTIME)),)
conditional_build: check_patch
	$(MAKE) -C$(KERNEL_DIR)/tools/lib/bpf install \
		prefix=$(PREFIX) bash_compdir=$(BCM_FSBUILD_DIR)/shared \
		CROSS_COMPILE=$(CROSS_COMPILE) EXTRA_CFLAGS="-I $(KERNEL_DIR)/tools/include -I$(BCM_FSBUILD_DIR)/public/include -I$(BCM_FSBUILD_DIR)/gpl/include " \
		LDFLAGS="-L$(BCM_FSBUILD_DIR)/public/lib$(BCM_INSTALL_SUFFIX_DIR) -L$(BCM_FSBUILD_DIR)/gpl/lib$(BCM_INSTALL_SUFFIX_DIR)"
	test -z $(FINAL_LIB_INSTALL_DIR) || mkdir -p $(FINAL_LIB_INSTALL_DIR);
	cp -d $(PREFIX)/lib$(BCM_INSTALL_SUFFIX_DIR)/$(SHARED_LIBS) $(FINAL_LIB_INSTALL_DIR)

else
conditional_build:
	@echo "skipping libbpf (not configured)"

endif

# The original libbpf Makefile will install the lib to gpl/lib64 when compiled by an aarch64 toolchain; 
# The patch is to modify the location to gpl/lib as other gpl libs even they are compiled by an aarch64 toolchain
check_patch:
	@if [ ! -e .patch_done ]; then \
		echo "Apply libbpf.patch"; \
		patch -b -s -p0 -d$(KERNEL_DIR)/tools/lib/bpf < $(LIB).patch; \
		touch .patch_done; \
	fi

# NOTE: make clean from within app does not do a proper job, so wiping out
# entire directory to ensure consistency.
clean:
	@$(MAKE) -C $(KERNEL_DIR)/tools/lib/bpf clean
	@if [ -e .patch_done ]; then \
		patch -b -s -p0 -R -d$(KERNEL_DIR)/tools/lib/bpf < $(LIB).patch; \
		rm .patch_done; \
	fi
	rm -f $(PREFIX)/lib/pkgconfig/$(LIB).pc
	rm -f $(PREFIX)/lib/$(LIB)*
	rm -rf $(PREFIX)/include/bpf/
	rm -f $(INSTALL_DIR)/lib/$(LIB)*

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

