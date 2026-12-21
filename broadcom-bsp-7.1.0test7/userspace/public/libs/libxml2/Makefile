
libxml2: conditional_build 

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

export LINUX_VER_STR TOOLCHAIN_PREFIX

VER = 2.15.4


ifneq ($(strip $(BUILD_LIBXML2)),)
conditional_build: all
else
conditional_build:
	@echo "skipping libxml2 (not configured)"
endif


libxml2/configure: libxml2-$(VER).tar.gz
	mkdir -p libxml2
	cd libxml2 ; tar --strip-components=1 -xzf ../libxml2-$(VER).tar.gz
	cd libxml2 ; patch -p1 -b < ../libxml2-$(VER).patch
	touch -c libxml2/configure
	@echo "libxml2 is untarred"

check_config: libxml2/Makefile

LIBXML2_CC = $(firstword $(CC))
LIBXML2_CXX = $(firstword $(CXX))

libxml2/Makefile: libxml2/configure
	cd libxml2 ; NOCONFIGURE=1 ./autogen.sh && ./configure --host=$(TOOLCHAIN_PREFIX) --enable-silent-rules --with-python=no --enable-static=no --without-history --without-legacy --without-zlib --without-http --without-threads --without-debug --prefix=$(BCM_FSBUILD_DIR)/public/ CC=$(LIBXML2_CC) CXX=$(LIBXML2_CXX)

all: check_config
	mkdir -p $(INSTALL_DIR)/lib/
	cd libxml2 ; $(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/libxml2/libtool"
	cd libxml2 ; $(MAKE) LIBTOOL="$(MLIBTOOL) --enable-shared $(CURR_DIR)/libxml2/libtool" install
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libxml2*.so* $(INSTALL_DIR)/lib/

clean:
	-rm -f $(INSTALL_DIR)/lib/libxml2*.so*
	-rm -rf libxml2

bcm_dorel_distclean: distclean

distclean:
	-rm -rf libxml2

shell:
	bash -i

