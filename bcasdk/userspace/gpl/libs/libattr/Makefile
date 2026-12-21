
attr: conditional_build 

# BRCM_SUPPORTS_MULTIARCH_BUILD

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

export LINUX_VER_STR TOOLCHAIN_PREFIX

BCM_HOST := $(TOOLCHAIN_PREFIX)

ifneq ($(strip $(BUILD_LIBATTR)),)
conditional_build: all
else
conditional_build:
	@echo "skipping libattr (not configured)"
endif

LIBNAME=attr-2.6.0
$(LIBNAME)/configure: $(LIBNAME).tar.xz
	tar -xf $(LIBNAME).tar.xz
	patch -p1 -b -s -d$(LIBNAME) < $(LIBNAME).patch
	touch -c $(LIBNAME)/configure
	@echo "$(LIBNAME) is untarred"

check_config: objs/$(PROFILE_ARCH)/Makefile

objs/$(PROFILE_ARCH)/Makefile: $(LIBNAME)/configure
	mkdir -p objs/$(PROFILE_ARCH)
	cd objs/$(PROFILE_ARCH) ; ac_cv_linux_vers=$(LINUX_VER_STR)  ../../$(LIBNAME)/configure --host=$(BCM_HOST) --prefix=$(BCM_FSBUILD_DIR)/gpl/ --enable-silent-rules

all: check_config
	mkdir -p $(INSTALL_DIR)/lib/gpl/
	cd objs/$(PROFILE_ARCH) ; $(MAKE)
	cd objs/$(PROFILE_ARCH) ; $(MAKE) install
	mkdir -p  $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	cp -d $(BCM_FSBUILD_DIR)/gpl/lib/libattr.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	rm -f $(BCM_FSBUILD_DIR)/gpl/lib/libattr.*a*

clean:
	rm -f $(INSTALL_DIR)/lib/gpl/libattr.so*
	-[ ! -e objs/$(PROFILE_ARCH)/Makefile ] || $(MAKE) -C objs/$(PROFILE_ARCH) uninstall 
	rm -rf objs
	rm -rf $(LIBNAME)

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

