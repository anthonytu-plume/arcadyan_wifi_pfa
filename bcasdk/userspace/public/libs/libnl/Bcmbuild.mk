libnl: conditional_build

ifeq ($(strip $(RDK_BUILD)),)
LIBNL_VER := 3.11.0
else
LIBNL_VER := 3.5.0
endif
LIBNL_TAR := libnl-$(LIBNL_VER).tar.gz
LIBNL_DIR := libnl
LIBNL_PATCH = libnl-$(LIBNL_VER).patch

# BRCM_SUPPORTS_MULTIARCH_BUILD

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

export LINUX_VER_STR TOOLCHAIN_PREFIX

ifneq ($(strip $(BUILD_LIBTEAM)),)
DISABLE_CLI=""
else
DISABLE_CLI="--disable-cli"
endif

ifneq ($(strip $(BUILD_LIBNL)),)
conditional_build: all
else
conditional_build:
ifneq ($(strip $(BCM_COND_HAVE_LIBNL)),)
	@echo "$(LIBNL_DIR) will be provided externally (not built by BDK build system)"
else
	@echo "skipping $(LIBNL_DIR) (not configured)"
endif
endif

libnl/configure: $(LIBNL_TAR)
	@mkdir -p libnl
	@cd libnl && tar --strip-components=1 -xkzf ../$(LIBNL_TAR)
	@-patch -p1 -b -s -d$(LIBNL_DIR) < $(LIBNL_PATCH)
	@find $(LIBNL_DIR)/include/linux-private -name '*.h' ! -name 'pkt_sched.h' -delete
	@sed -i '/\tinclude\/linux-private\/linux\//{ /pkt_sched\.h/!d }' \
		$(LIBNL_DIR)/Makefile.am $(LIBNL_DIR)/Makefile.in
	@touch -c $@

objs/$(PROFILE_ARCH)/Makefile: libnl/configure
	mkdir -p objs/$(PROFILE_ARCH)
	cd objs/$(PROFILE_ARCH) ; \
		../../libnl/configure \
			--host=$(TOOLCHAIN_PREFIX) \
			--prefix=$(BCM_FSBUILD_DIR)/public/ \
			--disable-static \
			$(DISABLE_CLI) \
			CPPFLAGS="-I$(CURR_DIR)/libnl/include/linux-private -I$(CURR_DIR)/libnl/include -I$(INC_INSTALL_KERNEL_HDR_PATH)/include" \
			;

all: objs/$(PROFILE_ARCH)/Makefile
	@mkdir -p $(INSTALL_DIR)/lib/
	@cd objs/$(PROFILE_ARCH) ; $(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/objs/$(PROFILE_ARCH)/libtool"
	@cd objs/$(PROFILE_ARCH) ; $(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/objs/$(PROFILE_ARCH)/libtool" install
ifeq ($(strip $(LIBNL_VER)),3.5.0)
	@cd objs/$(PROFILE_ARCH) ; cp -u lib/defs.h $(BCM_FSBUILD_DIR)/public/include/libnl3/
endif
	@mkdir -p  $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	@cp -du $(BCM_FSBUILD_DIR)/public/lib/libnl*.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)

clean:
	@rm -f $(INSTALL_DIR)/lib/libnl*.so*
	[ ! -e objs/$(PROFILE_ARCH)/Makefile ] || $(MAKE) -C objs/$(PROFILE_ARCH) uninstall clean
	rm -rf objs libnl

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

