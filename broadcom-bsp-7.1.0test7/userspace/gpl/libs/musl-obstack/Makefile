
all dynamic install: conditional_build


#
# Set our CommEngine directory (by splitting the pwd into two words
# at /userspace and taking the first word only).
# Then include the common defines under CommEngine.
# You do not need to modify this part.
#
CURR_DIR := $(shell pwd)
BUILD_DIR:=$(subst /userspace, /userspace,$(CURR_DIR))
BUILD_DIR:=$(word 1, $(BUILD_DIR))

PREFIX = $(BCM_FSBUILD_DIR)/gpl

include $(BUILD_DIR)/make.common

LIB = musl-obstack-1.2.3
LIB_NAME = musl-obstack

.PHONY: check_untar_patch_configure conditional_build check_versions

# build musl-obstack if musl (not GLIBC)
ifeq ($(strip $(BRCM_GLIBC)),)

conditional_build:
	rm -rf $(LIB);
	@if [ ! -e $(LIB)/config.log ]; then \
	    echo "Untarring original $(LIB) source"; \
	    tar zxvf $(LIB).tar.gz 2> /dev/null || true; \
	    echo "Building $(LIB) to $(INSTALL_DIR)/lib/gpl"; \
	    cd $(LIB); \
	    export PKG_CONFIG_LIBDIR=$(PREFIX)/lib; \
	    export PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig:$(BCM_FSBUILD_DIR)/public/lib/pkgconfig; \
	    ./bootstrap.sh ; \
	    ./configure --host=$(TOOLCHAIN_PREFIX) --prefix=$(PREFIX) --enable-silent-rules --libdir=$(PREFIX)/lib$(BCM_INSTALL_SUFFIX_DIR) \
	    CFLAGS=-s\ -Os\ -Wno-strict-aliasing || exit 1; \
	fi; \
	$(MAKE); \
	$(MAKE) install; \
	echo "Done building $(LIB_NAME)"
else
conditional_build: 
	@echo "skipping $(LIB_NAME) (not configured)"
endif

clean:
	rm -rf $(LIB)
	rm -f $(PREFIX)/lib/pkgconfig/musl-obstack.pc
	rm -f $(PREFIX)/lib/aarch64/pkgconfig/musl-obstack.pc
	rm -f $(PREFIX)/lib/libobstack*
	rm -f $(PREFIX)/lib/aarch64/libobstack*
	rm -f $(PREFIX)/include/obstack.h

# The next line is a hint to our release scripts
# GLOBAL_RELEASE_SCRIPT_CALL_DISTCLEAN
distclean: clean

