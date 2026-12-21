util-linux: conditional_build 

# BRCM_SUPPORTS_MULTIARCH_BUILD

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

# Patch
export LINUX_VER_STR TOOLCHAIN_PREFIX
export CFLAGS LDFLAGS
CFLAGS=-I$(BCM_FSBUILD_DIR)/public/include -I$(TOOLCHAIN_INCLUDE_DIR) -isystem $(TOOLCHAIN_INCLUDE_DIR) -I$(CURR_DIR)/$(APP)
LDFLAGS=-L$(BCM_FSBUILD_DIR)/public/lib -L$(BCM_FSINSTALL_DIR)/lib

COMPILE_OPTIONS=--disable-tls --without-tinfo --with-systemd=no --without-ncursesw --disable-wall --enable-libmount-force-mountinfo \
				--without-python --without-udev --disable-hwclock-gplv3 --with-bashcompletiondir=$(BCM_FSBUILD_DIR)/public/bashcompletion
INSTALL_OPTIONS=--program-suffix=".util-linux" --disable-makeinstall-setuid --disable-makeinstall-chown --disable-year2038 --disable-liblastlog2

# Avoid warnings for this oss applications.
CFLAGS+=-w

APP=util-linux-2.42.4
ifneq ($(strip $(BUILD_LIBUUID))$(strip $(BCM_COND_HAVE_LIBUUID)),)
conditional_build: all
else
conditional_build:
	@echo "skipping util-linux (BUILD_LIBUUID not configured)"
endif

$(APP)/configure:
	tar -xvzf $(APP).tar.gz
	touch -c $(APP)/configure
	@echo "util-linux is ready"

check_config: objs/$(PROFILE_ARCH)/Makefile

objs/$(PROFILE_ARCH)/Makefile: $(APP)/configure
	mkdir -p objs/$(PROFILE_ARCH)
	cd objs/$(PROFILE_ARCH) ; ac_cv_header_ncurses_h=no ac_cv_linux_vers=$(LINUX_VER_STR) ../../$(APP)/configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(BCM_FSBUILD_DIR)/public --enable-silent-rules $(COMPILE_OPTIONS) $(INSTALL_OPTIONS)

all: check_config
	$(MAKE) -C objs/$(PROFILE_ARCH)
	$(MAKE) -C objs/$(PROFILE_ARCH) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/objs/$(PROFILE_ARCH)/libtool" install
	mkdir -p $(BCM_FSINSTALL_DIR)/lib
	mkdir -p $(BCM_FSINSTALL_DIR)/sbin
	mkdir -p $(BCM_FSINSTALL_DIR)/bin
	cp -av objs/$(PROFILE_ARCH)/.libs/libblkid.so* $(BCM_FSINSTALL_DIR)/lib
	cp objs/$(PROFILE_ARCH)/.libs/blkid $(BCM_FSINSTALL_DIR)/sbin/blkid
	cp objs/$(PROFILE_ARCH)/setsid $(BCM_FSINSTALL_DIR)/bin/setsid
	cp objs/$(PROFILE_ARCH)/.libs/partx $(BCM_FSINSTALL_DIR)/bin/partx
	cp objs/$(PROFILE_ARCH)/.libs/sfdisk $(BCM_FSINSTALL_DIR)/bin/sfdisk
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libuuid.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libfdisk.so* $(INSTALL_DIR)/lib$(BCM_INSTALL_SUFFIX_DIR)
	# zRAM support: Install swap utilities and required libraries for DDR saving
	cp -av objs/$(PROFILE_ARCH)/.libs/libmount.so* $(BCM_FSINSTALL_DIR)/lib
	cp -av objs/$(PROFILE_ARCH)/.libs/libsmartcols.so* $(BCM_FSINSTALL_DIR)/lib
	cp objs/$(PROFILE_ARCH)/.libs/mkswap $(BCM_FSINSTALL_DIR)/sbin/mkswap
	cp objs/$(PROFILE_ARCH)/.libs/swapon $(BCM_FSINSTALL_DIR)/sbin/swapon
	cp objs/$(PROFILE_ARCH)/.libs/swapoff $(BCM_FSINSTALL_DIR)/sbin/swapoff

clean:
	rm -rf objs
	rm -rf $(APP)

bcm_dorel_distclean: distclean

distclean: clean

shell:
	bash -i

