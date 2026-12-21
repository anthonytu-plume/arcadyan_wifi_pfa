
libnghttp2: conditional_build 

CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(subst $(eval) ,,$(wordlist 2,$(words $(BUILD_DIR)),x $(BUILD_DIR)))
include $(BUILD_DIR)/make.common

CPPFLAGS += -I$(BCM_FSBUILD_DIR)/public/include
LDFLAGS  += -L$(BCM_FSBUILD_DIR)/public/lib
BCM_BLT32_FLAGS := CPPFLAGS="$(CPPFLAGS)" LDFLAGS="$(LDFLAGS)"


export LINUX_VER_STR TOOLCHAIN_PREFIX

# Avoid warnings for this oss applications.
CFLAGS+=-w
export CFLAGS

# Keep forced-include filenames from becoming mlibtool archive inputs.
MLIBTOOL_CFLAGS = $(subst -include ,-include,$(CFLAGS))
ifeq ($(strip $(DESKTOP_LINUX)),y)
MLIBTOOL_CFLAGS = $(subst -include ,-include,$(BCM_LD_FLAGS))
endif

APP = nghttp2-1.70.0
ifneq ($(strip $(BUILD_LIBCURL_WITH_HTTP2)),)
conditional_build: all
else
conditional_build:
	@echo "skipping libnghttp2 (not configured)"
endif


libnghttp2/configure: $(APP).tar.gz
	if [ ! -e libnghttp2/configure ]; then \
		rm -rf libnghttp2; \
		mkdir -p libnghttp2; \
		cd libnghttp2 ; tar --strip-components=1 -xzf ../$(APP).tar.gz; \
	fi; 
	@echo "libnghttp2 is untarred" 

check_config: libnghttp2/Makefile

libnghttp2/Makefile: libnghttp2/configure
	cd libnghttp2 ; ./configure --prefix=$(BCM_FSBUILD_DIR)/public/ --enable-silent-rules --enable-lib-only --host=$(TOOLCHAIN_PREFIX) $(BCM_BLT32_FLAGS) --without-cunit;

all: check_config
	mkdir -p $(INSTALL_DIR)/lib/public/
	cd libnghttp2 ; $(MAKE) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/libnghttp2/libtool" CFLAGS="$(MLIBTOOL_CFLAGS)"
	cd libnghttp2 ; $(MAKE) LIBTOOL="$(MLIBTOOL) $(CURR_DIR)/libnghttp2/libtool" CFLAGS="$(MLIBTOOL_CFLAGS)" install
	chmod 755 $(BCM_FSBUILD_DIR)/public/lib/libnghttp2*.so*
	chmod 644 $(BCM_FSBUILD_DIR)/public/lib/libnghttp2*.a
	cp -d $(BCM_FSBUILD_DIR)/public/lib/libnghttp2*.so* $(INSTALL_DIR)/lib/public

clean:
	-rm -f $(INSTALL_DIR)/lib/public/libnghttp2*.so*
	-rm -f $(BCM_FSBUILD_DIR)/public/lib/libnghttp2*.*
	-rm -rf $(BCM_FSBUILD_DIR)/public/include/nghttp2
	-rm -rf libnghttp2

bcm_dorel_distclean: distclean

distclean:
	-rm -rf libnghttp2

shell:
	bash -i

