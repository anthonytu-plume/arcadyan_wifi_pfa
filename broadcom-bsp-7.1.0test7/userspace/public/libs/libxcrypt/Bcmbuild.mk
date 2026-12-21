LIB := libxcrypt

all install: conditional_build


CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common


LIB_INSTALL_DIR       := $(BCM_FSBUILD_DIR)/public/lib
FINAL_LIB_INSTALL_DIR := $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)

export ARCH CFLAGS LIB_INSTALL_DIR BCM_FSBUILD_DIR BCM_FSINSTALL_DIR TOOLCHAIN_PREFIX

GCC_MAJOR_VERSION := $(shell $(CC) -dumpversion | cut -d. -f1)
IS_GCC15_ABOVE := $(shell expr "$(GCC_MAJOR_VERSION)" ">=" "15")
export IS_GCC15_ABOVE


ifneq ($(strip $(BUILD_LIBXCRYPT)),)
conditional_build:
	$(MAKE) -f Makefile install
	mkdir -p $(FINAL_LIB_INSTALL_DIR)
	cp -d $(LIB_INSTALL_DIR)/libcrypt*.so* $(FINAL_LIB_INSTALL_DIR)
else
conditional_build:
	@echo "skipping $(LIB) (not configured)"
endif

clean:
	rm -f $(FINAL_LIB_INSTALL_DIR)/libcrypt*.so*
	-$(MAKE) -f Makefile clean

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

shell:
	bash -i
